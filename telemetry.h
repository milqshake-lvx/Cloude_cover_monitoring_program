#ifndef TELEMETRY_H

#define _CRT_SECURE_NO_DEPRECATE
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <locale.h>

#define MAX_N 100
#define MAX_DUP 10
#define K 2
#define L 0.8f
#define D 5.0f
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

int read_measurements(char* filename, float lat[], float qry[], float rpc[], int* n_out);
void pick_best_pair(float raw[][MAX_DUP], int cnt[], float out[], int max_step);
float print_comp_stats(char* name, float arr[], int count);

float calc_q(float x_curr, float x_prev, float d);
int get_state(float q, float l);
char* state_name(int st);
int is_incident(int st_lat, int st_qry, int st_rpc);
int find_incidents(StepResult results[], int count, Incident peaks[]);

float calc_mean(float arr[], int count);
float calc_min(float arr[], int count);
float calc_max(float arr[], int count);
float calc_range(float arr[], int count);
float calc_coefficient_of_variation(float arr[], int count);
float compare_interval_parts(float arr[], int count);
int compare_components(float mean_lat, float mean_qry, float mean_rpc);
#endif // !TELEMERTY_H
