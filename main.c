#define _CRT_SECURE_NO_DEPRECATE
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <locale.h>

#define MAX_N 100
#define MAX_DUP 10
#define K 2
#define L_CRIT 0.8f
#define D_NORM 5.0f
#define EPS 1e-5f
#define INPUT_FILE "data.txt"

typedef struct {
	int time;
	int type;
	int count;
	float value;
} Incident;

typedef struct {
	int time;
	float q_lat;
	float q_qry;
	float q_rpc;
	int st_lat;
	int st_qry;
	int st_rpc;
	int has_incident;
	int incident_count;
} StepResult;

int read_measurements(const char* filename, float lat[], float qry[], float rpc[], int* n_out);
static void pick_best_pair(float raw[][MAX_DUP], int cnt[], float out[], int max_step);
float calc_q(float x_curr, float x_prev, float d);
int get_state(float q, float l);
static const char* state_name(int st);
int is_incident(int st_lat, int st_qry, int st_rpc);
int find_incidents(const StepResult results[], int count, Incident peaks[]);
float calc_mean(const float arr[], int count);
float calc_min(const float arr[], int count);
float calc_max(const float arr[], int count);
float calc_range(const float arr[], int count);
float calc_coefficient_of_variation(const float arr[], int count);
float compare_interval_parts(const float arr[], int count);
int compare_components(float mean_lat, float mean_qry, float mean_rpc);

int main() {
	float lat[MAX_N], qry[MAX_N], rpc[MAX_N];
	StepResult results[MAX_N];
	Incident incidents[MAX_N];
	float q_lat_arr[MAX_N], q_qry_arr[MAX_N], q_rpc_arr[MAX_N];
	int n = 0, res_count = 0, inc_count = 0, i, t, status, best_comp;
	float q_lat, q_qry, q_rpc;
	int st_lat, st_qry, st_rpc;

	setlocale(LC_ALL, "ru_RU.UTF-8");
	setlocale(LC_NUMERIC, "C");

	printf("Программа анализа телеметрии облачной инфраструктуры.\n"
		"Вариант 20 (Этапы 1-4)\n"
		"Параметры: k = %d; L = %.1f; D = %.1f\n\n", K, L_CRIT, D_NORM);

	status = read_measurements(INPUT_FILE, lat, qry, rpc, &n);
	if (status != 0) {
		printf("Ошибка чтения файла '%s' (код %d).\n", INPUT_FILE, status);
		return 1;
	}
	if (n <= K) {
		printf("Недостаточно отсчетов для анализа: получено %d, требуется больше %d.\n", n, K);
		return 1;
	}

	for (i = K; i < n; i++) {
		t = i + 1;
		q_lat = calc_q(lat[i], lat[i - K], D_NORM);
		q_qry = calc_q(qry[i], qry[i - K], D_NORM);
		q_rpc = calc_q(rpc[i], rpc[i - K], D_NORM);
		st_lat = get_state(q_lat, L_CRIT);
		st_qry = get_state(q_qry, L_CRIT);
		st_rpc = get_state(q_rpc, L_CRIT);

		printf("--- Отсчет %d (в паре с отсчетом %d) ---\n", t, t - K);
		printf("LAT: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, lat[i], t - K, lat[i - K], q_lat, state_name(st_lat));
		printf("QRY: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, qry[i], t - K, qry[i - K], q_qry, state_name(st_qry));
		printf("RPC: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, rpc[i], t - K, rpc[i - K], q_rpc, state_name(st_rpc));

		results[res_count].time = t;
		results[res_count].q_lat = q_lat;
		results[res_count].q_qry = q_qry;
		results[res_count].q_rpc = q_rpc;
		results[res_count].st_lat = st_lat;
		results[res_count].st_qry = st_qry;
		results[res_count].st_rpc = st_rpc;
		results[res_count].has_incident = is_incident(st_lat, st_qry, st_rpc);
		results[res_count].incident_count = results[res_count].has_incident
			? (st_lat != 0) + (st_qry != 0) + (st_rpc != 0) : 0;

		if (results[res_count].has_incident) {
			printf("-> ИНЦИДЕНТ! Время=%d, Тип=1, Кол-во=%d, Значение=%.2f\n",
				t, results[res_count].incident_count, q_lat);
		}
		else {
			printf("-> Инцидентов нет\n");
		}

		q_lat_arr[res_count] = q_lat;
		q_qry_arr[res_count] = q_qry;
		q_rpc_arr[res_count] = q_rpc;
		res_count++;
		printf("\n");
	}

	inc_count = find_incidents(results, res_count, incidents);
	printf("=== Сводка инцидентов (всего: %d) ===\n", inc_count);
	for (i = 0; i < inc_count; i++) {
		printf("Инцидент #%d: отсчет=%d, тип=%d, проблемных компонентов=%d, Q_LAT=%.2f\n",
			i + 1, incidents[i].time, incidents[i].type, incidents[i].count, incidents[i].value);
	}
	puts("\n=== Статистический анализ показателя Q ===");
	puts("Компонент | Среднее |   Мин   |  Макс   | Размах  | Коэф. вар. (%%)\n"
		"------------------------------------------------------------------");
	printf("LAT       | %7.2f | %7.2f | %7.2f | %7.2f | %13.2f\n",
		calc_mean(q_lat_arr, res_count), calc_min(q_lat_arr, res_count),
		calc_max(q_lat_arr, res_count), calc_range(q_lat_arr, res_count),
		calc_coefficient_of_variation(q_lat_arr, res_count));
	printf("QRY       | %7.2f | %7.2f | %7.2f | %7.2f | %13.2f\n",
		calc_mean(q_qry_arr, res_count), calc_min(q_qry_arr, res_count),
		calc_max(q_qry_arr, res_count), calc_range(q_qry_arr, res_count),
		calc_coefficient_of_variation(q_qry_arr, res_count));
	printf("RPC       | %7.2f | %7.2f | %7.2f | %7.2f | %13.2f\n\n",
		calc_mean(q_rpc_arr, res_count), calc_min(q_rpc_arr, res_count),
		calc_max(q_rpc_arr, res_count), calc_range(q_rpc_arr, res_count),
		calc_coefficient_of_variation(q_rpc_arr, res_count));

	puts("=== Сравнение второй и первой половин интервала (дельта средних Q) ===");
	printf("LAT: %+.2f | QRY: %+.2f | RPC: %+.2f\n\n",
		compare_interval_parts(q_lat_arr, res_count),
		compare_interval_parts(q_qry_arr, res_count),
		compare_interval_parts(q_rpc_arr, res_count));

	best_comp = compare_components(
		calc_mean(q_lat_arr, res_count),
		calc_mean(q_qry_arr, res_count),
		calc_mean(q_rpc_arr, res_count));
	puts("=== Сравнение компонентов по среднему отклонению |Q| ===");
	printf("Наибольшее среднее отклонение у компонента: %s\n",
		best_comp == 1 ? "LAT" : (best_comp == 2 ? "QRY" : "RPC"));

	return 0;
}

static void pick_best_pair(float raw[][MAX_DUP], int cnt[], float out[], int max_step) {
	int i, a, b;
	float best_diff, diff;

	for (i = K; i < max_step; i++) {
		if (cnt[i] <= 1 && cnt[i - K] <= 1) continue;
		best_diff = -1.0f;
		for (a = 0; a < cnt[i]; a++) {
			for (b = 0; b < cnt[i - K]; b++) {
				diff = fabsf(raw[i][a] - raw[i - K][b]);
				if (diff > best_diff) {
					best_diff = diff;
					out[i] = raw[i][a];
					out[i - K] = raw[i - K][b];
				}
			}
		}
	}
}

int read_measurements(const char* filename, float lat[], float qry[], float rpc[], int* n_out) {
	FILE* fp;
	float raw_lat[MAX_N][MAX_DUP], raw_qry[MAX_N][MAX_DUP], raw_rpc[MAX_N][MAX_DUP];
	int cnt_lat[MAX_N] = { 0 }, cnt_qry[MAX_N] = { 0 }, cnt_rpc[MAX_N] = { 0 };
	float val, * comp_values;
	int step, max_step = 0, read_items = 0, i, idx, scanned, * comp_count;
	char code[16];

	if ((fp = fopen(filename, "r")) == NULL) return -1;

	while ((scanned = fscanf(fp, "%f %d %15s", &val, &step, code)) != EOF) {
		if (scanned != 3) {
			fclose(fp);
			return -2;
		}
		if (step < 1 || step > MAX_N) {
			fclose(fp);
			return -3;
		}
		idx = step - 1;
		if (strcmp(code, "LAT") == 0) {
			comp_values = raw_lat[idx];
			comp_count = &cnt_lat[idx];
		}
		else if (strcmp(code, "QRY") == 0) {
			comp_values = raw_qry[idx];
			comp_count = &cnt_qry[idx];
		}
		else if (strcmp(code, "RPC") == 0) {
			comp_values = raw_rpc[idx];
			comp_count = &cnt_rpc[idx];
		}
		else { fclose(fp); return -5; }

		if (*comp_count >= MAX_DUP) {
			fclose(fp);
			return -4;
		}
		comp_values[*comp_count] = val;
		*comp_count += 1;

		if (step > max_step) max_step = step;
		read_items++;
	}
	fclose(fp);

	if (read_items == 0 || max_step == 0) return -6;

	for (i = 0; i < max_step; i++) {
		if (cnt_lat[i] == 0 || cnt_qry[i] == 0 || cnt_rpc[i] == 0) return -7;
		lat[i] = raw_lat[i][0];
		qry[i] = raw_qry[i][0];
		rpc[i] = raw_rpc[i][0];
	}

	pick_best_pair(raw_lat, cnt_lat, lat, max_step);
	pick_best_pair(raw_qry, cnt_qry, qry, max_step);
	pick_best_pair(raw_rpc, cnt_rpc, rpc, max_step);

	*n_out = max_step;
	return 0;
}

float calc_q(float x_curr, float x_prev, float d) {
	return (fabsf(d) < EPS) ? 0.0f : (x_curr - x_prev) / d;
}

int get_state(float q, float l) {
	if (q < -l - EPS) return -1;
	if (q > l + EPS) return 1;
	return 0;
}

static const char* state_name(int st) {
	if (st == -1) return "СНИЖЕНИЕ";
	if (st == 1) return "РОСТ";
	return "НОРМА";
}

int is_incident(int st_lat, int st_qry, int st_rpc) {
	return (st_lat != 0) && (st_qry != 0 || st_rpc != 0);
}

int find_incidents(const StepResult results[], int count, Incident peaks[]) {
	int i, found = 0;
	for (i = 0; i < count; i++) {
		if (results[i].has_incident) {
			peaks[found].time = results[i].time;
			peaks[found].type = 1;
			peaks[found].count = results[i].incident_count;
			peaks[found].value = results[i].q_lat;
			found++;
		}
	}
	return found;
}

float calc_mean(const float arr[], int count) {
	float sum = 0.0f;
	int i;
	if (count <= 0) return 0.0f;
	for (i = 0; i < count; i++) sum += arr[i];
	return sum / (float)count;
}

float calc_min(const float arr[], int count) {
	float min_val;
	int i;
	if (count <= 0) return 0.0f;
	min_val = arr[0];
	for (i = 1; i < count; i++) if (arr[i] < min_val) min_val = arr[i];
	return min_val;
}

float calc_max(const float arr[], int count) {
	float max_val;
	int i;
	if (count <= 0) return 0.0f;
	max_val = arr[0];
	for (i = 1; i < count; i++) if (arr[i] > max_val) max_val = arr[i];
	return max_val;
}

float calc_range(const float arr[], int count) {
	return (count <= 0) ? 0.0f : calc_max(arr, count) - calc_min(arr, count);
}

float calc_coefficient_of_variation(const float arr[], int count) {
	float mean, sq_sum = 0.0f, std_dev;
	int i;
	mean = calc_mean(arr, count);
	if (count <= 1) return 0.0f;
	if (fabsf(mean) < EPS) return 0.0f;
	for (i = 0; i < count; i++) sq_sum += (arr[i] - mean) * (arr[i] - mean);
	std_dev = sqrtf(sq_sum / (float)count);
	return (std_dev / fabsf(mean)) * 100.0f;
}

float compare_interval_parts(const float arr[], int count) {
	int mid;
	if (count < 2) return 0.0f;
	mid = count / 2;
	return calc_mean(arr + mid, count - mid) - calc_mean(arr, mid);
}

int compare_components(float mean_lat, float mean_qry, float mean_rpc) {
	float a = fabsf(mean_lat);
	float b = fabsf(mean_qry);
	float c = fabsf(mean_rpc);
	if (a >= b && a >= c) return 1;
	if (b >= a && b >= c) return 2;
	return 3;
}
