#include <stdio.h>
#include <locale.h>

#define N 5

float calc_q(float, float, float);
int get_state(float, float);
int is_incident(int, int, int);
void print_state(int);
int read_measurements(float lat[], float qry[], float rpc[], int n);

typedef struct {
	int time;
	int type;
	int count;
	float value;
} Incident;

int main() {
	int k = 2; float L = 0.8; float D = 5.0;
	int t;
	float q_lat, q_qry, q_rpc;
	int state_lat, state_qry, state_rpc;
	float lat[N], qry[N], rpc[N];

	setlocale(LC_CTYPE, ".utf-8");
	read_measurements(lat, qry, rpc, N);

	printf("Программа анализа телеметрии облачной инфраструктуры.\n"
		   "Вариант 20\n"
		   "Параметры: k = %d; L = %.1f; D = %.1f\n\n", k, L, D);

	for (int i = k; i < N; i++) {
		t = i + 1;
		printf("--- Отсчет %d (в паре с отсчетом %d) ---\n", t, t - k);

		q_lat = calc_q(lat[i], lat[i - k], D);
		state_lat = get_state(q_lat, L);
		printf("LAT: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | ", t, lat[i], t - k, lat[i - k], q_lat);
		print_state(state_lat);

		q_qry = calc_q(qry[i], qry[i - k], D);
		state_qry = get_state(q_qry, L);
		printf("QRY: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | ", t, qry[i], t - k, qry[i - k], q_qry);
		print_state(state_qry);

		q_rpc = calc_q(rpc[i], rpc[i - k], D);
		state_rpc = get_state(q_rpc, L);
		printf("RPC: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | ", t, rpc[i], t - k, rpc[i - k], q_rpc);
		print_state(state_rpc);

		if (is_incident(state_lat, state_qry, state_rpc)) {
			Incident inc;
			inc.time = t;
			inc.type = 1;
			inc.count = (state_lat != 0) + (state_qry != 0) + (state_rpc != 0);
			inc.value = q_lat;

			printf("-> ИНЦИДЕНТ! Время=%d, Тип=%d, Кол-во=%d, Значение=%.2f\n",
				inc.time, inc.type, inc.count, inc.value);
		}
		else {
			printf("-> Инцидентов нет\n");
		}

		printf("\n");
	}

	return 0;
}

int read_measurements(float lat[], float qry[], float rpc[], int n) {
	float src_lat[N] = { 43.7f, 44.2f, 44.7f, 50.6f, 51.1f };
	float src_qry[N] = { 53.8f, 57.2f, 55.2f, 53.2f, 51.2f };
	float src_rpc[N] = { 32.0f, 31.3f, 30.6f, 37.5f, 34.5f };

	if (n <= 0) {
		return -1;
	}

	for (int i = 0; i < n && i < N; i++) {
		lat[i] = src_lat[i];
		qry[i] = src_qry[i];
		rpc[i] = src_rpc[i];
	}

	return 0;
}

float calc_q(float x_curr, float x_prev, float d) {
	return (x_curr - x_prev) / d;
}

int get_state(float q, float l) {
	if (q < -l - 1e-5f) return -1;
	if (q > l + 1e-5f) return 1; /* На всякий случай прибавляем погрешность */
	return 0;
}

void print_state(int state) {
	switch (state) {
	case -1: printf("СНИЖЕНИЕ\n"); break;
	case 1: printf("РОСТ\n"); break;
	default: printf("НОРМА\n");
	}
}

int is_incident(int st_lat, int st_qry, int st_rpc) {
	return (st_lat != 0) && (st_qry != 0 || st_rpc != 0);
}
