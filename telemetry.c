#include "telemetry.h"

void pick_best_pair(float raw[][MAX_DUP], int cnt[], float arr[], int max_step) {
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
					arr[i] = raw[i][a];
					arr[i - K] = raw[i - K][b];
				}
			}
		}
	}
}

int read_measurements(char* filename, float lat[], float qry[], float rpc[], int* n_out) {
	FILE* fp;
	float raw_lat[MAX_N][MAX_DUP], raw_qry[MAX_N][MAX_DUP], raw_rpc[MAX_N][MAX_DUP];
	int cnt_lat[MAX_N] = { 0 }, cnt_qry[MAX_N] = { 0 }, cnt_rpc[MAX_N] = { 0 };
	float val, * comp_values;
	int step, max_step = 0, i, idx, scanned, * comp_count;
	char code[16];

	if ((fp = fopen(filename, "r")) == NULL) return -1;

	while ((scanned = fscanf(fp, "%f %d %15s", &val, &step, code)) != EOF) {
		if (scanned != 3) {
			fclose(fp);
			return -2;
		}
		if (step < 1 || step > MAX_N) {
			fclose(fp);
			return -5;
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
		else {
			fclose(fp);
			return -3;
		}

		if (*comp_count >= MAX_DUP) {
			fclose(fp);
			return -4;
		}

		comp_values[*comp_count] = val;
		*comp_count += 1;

		if (step > max_step) max_step = step;
	}
	fclose(fp);

	for (i = 0; i < max_step; i++) {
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

void print_comp_stats(char* name, float arr[], int count) {
	printf("%-9s | %7.2f | %7.2f | %7.2f | %7.2f | %10.2f\n", 
		name, calc_mean(arr, count), calc_min(arr, count),
		calc_max(arr, count), calc_range(arr, count),
		calc_coefficient_of_variation(arr, count));
}

float calc_q(float x_curr, float x_prev, float d) {
	return (fabsf(d) < EPS) ? 0.0f : (x_curr - x_prev) / d;
}

int get_state(float q, float l) {
	if (q < -l - EPS) return -1;
	if (q > l + EPS) return 1;
	return 0;
}

char* state_name(int st) {
	if (st == -1) return "СНИЖЕНИЕ";
	if (st == 1) return "РОСТ";
	return "НОРМА";
}

int is_incident(int st_lat, int st_qry, int st_rpc) {
	return (st_lat != 0) && (st_qry != 0 || st_rpc != 0);
}

int find_incidents(StepResult results[], int count, Incident peaks[]) {
	int found = 0;
	for (int i = 0; i < count; i++) {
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

float calc_mean(float arr[], int count) {
	float sum = 0.0f;
	if (count <= 0) return 0.0f;
	for (int i = 0; i < count; i++) sum += arr[i];
	return sum / (float)count;
}

float calc_min(float arr[], int count) {
	if (count <= 0) return 0.0f;
	float min_val = arr[0];
	for (int i = 1; i < count; i++) if (arr[i] < min_val) min_val = arr[i];
	return min_val;
}

float calc_max(float arr[], int count) {
	if (count <= 0) return 0.0f;
	float max_val = arr[0];
	for (int i = 1; i < count; i++) if (arr[i] > max_val) max_val = arr[i];
	return max_val;
}

float calc_range(float arr[], int count) {
	return (count <= 0) ? 0.0f : calc_max(arr, count) - calc_min(arr, count);
}

float calc_coefficient_of_variation(float arr[], int count) {
	float sq_sum = 0.0f, sigma;
	float mean = calc_mean(arr, count);
	if (count <= 1) return 0.0f;
	if (fabsf(mean) < EPS) return 0.0f;
	for (int i = 0; i < count; i++) {
		sq_sum += (arr[i] - mean) * (arr[i] - mean);
	}
	sigma = sqrtf(sq_sum / (float)count);
	return (sigma / fabsf(mean)) * 100.0f;
}

float compare_interval_parts(float arr[], int count) {
	if (count < 2) return 0.0f;
	int mid = count / 2;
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