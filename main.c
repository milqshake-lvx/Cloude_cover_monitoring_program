#include "telemetry.h"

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

	printf("zПрограмма анализа телеметрии облачной инфраструктуры.\n"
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
	printf("Наибольшее отклонение у компонента: %s\n",
		best_comp == 1 ? "LAT" : (best_comp == 2 ? "QRY" : "RPC"));

	return 0;
}

