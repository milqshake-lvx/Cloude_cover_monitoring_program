#include "telemetry.h"

int main() {
	float lat[MAX_N], qry[MAX_N], rpc[MAX_N];
	StepResult results[MAX_N];
	Incident incidents[MAX_N];
	float q_lat_arr[MAX_N], q_qry_arr[MAX_N], q_rpc_arr[MAX_N];
	int n = 0, res_count = 0, inc_count = 0, i, idx, t, choice = -1, status, best_comp;
	float q_lat, q_qry, q_rpc, mean_lat, mean_qry, mean_rpc;
	int st_lat, st_qry, st_rpc;

	setlocale(LC_ALL, "ru_RU.UTF-8");
	setlocale(LC_NUMERIC, "C");

	printf("Программа анализа телеметрии облачной инфраструктуры.\n"
		"Вариант 20 (Этапы 1-4)\n"
		"Параметры: k = %d; L = %.1f; D = %.1f\n", K, L, D);

	status = read_measurements(INPUT_FILE, lat, qry, rpc, &n);
	if (status != 0) {
		printf("Ошибка чтения файла (код %d).\n", status);
		return -1;
	}
	if (n <= K) {
		printf("Недостаточно отсчетов для анализа: получено %d, требуется больше %d\n", n, K);
		return -1;
	}

	for (i = K; i < n; i++) {
		t = i + 1;
		q_lat = calc_q(lat[i], lat[i - K], D);
		q_qry = calc_q(qry[i], qry[i - K], D);
		q_rpc = calc_q(rpc[i], rpc[i - K], D);
		st_lat = get_state(q_lat, L);
		st_qry = get_state(q_qry, L);
		st_rpc = get_state(q_rpc, L);

		results[res_count].time = t;
		results[res_count].q_lat = q_lat;
		results[res_count].q_qry = q_qry;
		results[res_count].q_rpc = q_rpc;
		results[res_count].st_lat = st_lat;
		results[res_count].st_qry = st_qry;
		results[res_count].st_rpc = st_rpc;
		results[res_count].has_incident = is_incident(st_lat, st_qry, st_rpc);
		results[res_count].incident_count = results[res_count].has_incident ? (st_lat != 0) + (st_qry != 0) + (st_rpc != 0) : 0;

		q_lat_arr[res_count] = q_lat;
		q_qry_arr[res_count] = q_qry;
		q_rpc_arr[res_count] = q_rpc;
		res_count++;
	}
	inc_count = find_incidents(results, res_count, incidents);

	while (choice != 0) {
		puts("\n-------- Меню -----------\n"
			"1. Вывести подробную информацию по всем отсчётам\n"
			"2. Вывести сводку инцидентов\n"
			"3. Вывести статистический анализ показателя Q\n"
			"4. Вывести сравнение второй и первой половин интервала\n"
			"5. Вывести сравенние компонентов по среднему отклонению\n"
			"0 - Выход из программы\n");
		printf("Выбери действие: ");
		if (scanf("%d", &choice) != 1) return -1;

		switch (choice) {
		case 1:
			for (i = K; i < n; i++) {
				t = i + 1;
				idx = i - K;
				printf("--- Отсчет %d (в паре с отсчетом %d) ---\n", t, t - K);
				printf("LAT: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, lat[i], t - K, lat[idx], results[idx].q_lat, state_name(results[idx].st_lat));
				printf("QRY: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, qry[i], t - K, qry[idx], results[idx].q_qry, state_name(results[idx].st_qry));
				printf("RPC: X[%d]=%.1f, X[%d]=%.1f -> Q = %-5.2f | %s\n", t, rpc[i], t - K, rpc[idx], results[idx].q_rpc, state_name(results[idx].st_rpc));

				if (results[idx].has_incident) {
					printf("-> ИНЦИДЕНТ! Время=%d, Тип=1, Кол-во=%d, Значение=%.2f\n\n", t, results[idx].incident_count, results[idx].q_lat);
				}
				else puts("-> Инцидентов нет\n");
			}
			break;

		case 2:
			printf("=== Сводка инцидентов (всего: %d) ===\n", inc_count);
			for (i = 0; i < inc_count; i++) {
				printf("Инцидент #%d: отсчет=%d, тип=%d, проблемных компонентов=%d, Q_LAT=%.2f\n",
					i + 1, incidents[i].time, incidents[i].type, incidents[i].count, incidents[i].value);
			}
			break;

		case 3:
			puts("\n=== Статистический анализ показателя Q ===");
			puts("Компонент | Среднее |   Мин   |  Макс   | Размах  | Коэф. вариации (%%)\n"
				"------------------------------------------------------------------------");
			print_comp_stats("LAT", q_lat_arr, res_count);
			print_comp_stats("QRY", q_qry_arr, res_count);
			print_comp_stats("RPC", q_rpc_arr, res_count);
			break;
		
		case 4:
			puts("\n=== Сравнение второй и первой половин интервала (дельта средних Q) ===");
			printf("LAT: %+.2f | QRY: %+.2f | RPC: %+.2f\n",
				compare_interval_parts(q_lat_arr, res_count),
				compare_interval_parts(q_qry_arr, res_count),
				compare_interval_parts(q_rpc_arr, res_count));
			break;

		case 5:
			puts("=== Сравнение компонентов по среднему отклонению |Q| ===");
			mean_lat = calc_mean(q_lat_arr, res_count);
			mean_qry = calc_mean(q_qry_arr, res_count);
			mean_rpc = calc_mean(q_rpc_arr, res_count);
			best_comp = compare_components(mean_lat, mean_qry, mean_rpc);
			printf("Наибольшее отклонение у компонента: %s\n", best_comp == 1 ? "LAT" : (best_comp == 2 ? "QRY" : "RPC"));
			break;

		case 0:
			puts("Выход из программы");
			break;

		default:
			puts("Ты ввёл неверный номер команды");
		}
	}

	return 0;
}
