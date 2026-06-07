#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <time.h>
#include <sys/types.h>

enum POLICIES {
	FIFO = 0,
	SJF,
	RR,
	STCF,
	UNKNOWN,
	NUM_OF_POLICIES
};

uint32_t min(uint32_t a, uint32_t b){
	if(a < b)
		return a;
	return b;
}

uint32_t max(uint32_t a, uint32_t b){
	if(a > b)
		return a;
	return b;
}

typedef struct {
	uint32_t job_id;
	uint32_t starting_time;
	uint32_t lasting_time;
	uint32_t before_completion;
} Job;


const char* POLICIES_NAMES[NUM_OF_POLICIES] = {
	"FIFO",
	"SJF",
	"RR",
	"STCF",
	"UNKNOWN"
};

int compare_with_lasting_time(const void* val_ptr1, const void* val_ptr2){
	uint32_t val1 = ((Job*)val_ptr1)->starting_time;
	uint32_t val2 = ((Job*)val_ptr2)->starting_time;
	if(val1 < val2)
		return -1;
	else if(val1 > val2)
		return 1;
	val1 = ((Job*)val_ptr1)->lasting_time;
	val2 = ((Job*)val_ptr2)->lasting_time;
	if(val1 < val2)
		return -1;
	else if(val1 > val2)
		return 1;
	return 0;
}

int compare_only_by_starting_time(const void* val_ptr1, const void* val_ptr2){
	uint32_t val1 = ((Job*)val_ptr1)->starting_time;
	uint32_t val2 = ((Job*)val_ptr2)->starting_time;
	if(val1 < val2)
		return -1;
	else if(val1 > val2)
		return 1;
	return 0;
}

void print_help_info(){
	printf("Available options:\n");
	printf("  -p\tspecifies scheduling policy\n");
	printf("  -l\tspecifies tasks order and lasting time\n");
	printf("  -s\tspecifies seed for random lasting time generation\n");
	printf("  -j\tspecifies number of jobs\n");
	printf("  -q\tspecifies quant time value (for round robin)\n");
	exit(0);
}

enum POLICIES extract_policy(const char* policy_str){
	if(strcmp(policy_str, "FIFO") == 0)
		return FIFO;
	else if(strcmp(policy_str, "SJF") == 0)
		return SJF;
	else if(strcmp(policy_str, "RR") == 0)
		return RR;
	else if(strcmp(policy_str, "STCF") == 0)
		return STCF;
	return UNKNOWN;
}


void handle_RR(Job* job_list, uint32_t number_of_jobs, uint32_t quant_value, uint8_t use_trace){
	Job* jobs_copy = (Job*)malloc(sizeof(Job)*number_of_jobs);
	memcpy(jobs_copy, job_list, sizeof(Job)*number_of_jobs);
	uint32_t prev_quant_end_time = UINT32_MAX;
	uint32_t number_of_finished_jobs = 0;
	uint32_t number_of_active_jobs = 0;
	uint32_t total_response_time = 0;
	uint32_t total_turnaround_time = 0;
	uint32_t closest_not_started_job_time = UINT32_MAX;
	double average_response_time = -1;
	double average_turnaround_time = -1;

	int32_t* response_times = (int32_t*)malloc(sizeof(int32_t)*number_of_jobs);

	for(uint32_t i = 0; i < number_of_jobs; i++){
		response_times[i] = -1;
		if(jobs_copy[i].starting_time < prev_quant_end_time)
			prev_quant_end_time = jobs_copy[i].starting_time;
	}

	int stop = 0;

	while(number_of_finished_jobs != number_of_jobs && !stop){
		closest_not_started_job_time = UINT32_MAX;
		number_of_active_jobs = 0;
		for(int i = 0; i < number_of_jobs; i++){
			if(jobs_copy[i].before_completion == 0)
				continue;

			else if(jobs_copy[i].starting_time > prev_quant_end_time){
				closest_not_started_job_time = min(closest_not_started_job_time, job_list[i].starting_time);
				break;
			}

			number_of_active_jobs++;

			if(use_trace){
				printf("  Job %d) Started: %d, running for %d ticks, time before completion %d ticks\n", jobs_copy[i].job_id, prev_quant_end_time, min(jobs_copy[i].before_completion, quant_value), jobs_copy[i].before_completion);
			}

			if(response_times[i] == -1) {
				response_times[i] = prev_quant_end_time - job_list[i].starting_time;
				if(use_trace)
					printf("  Job %d) Response time: %d\n\n", jobs_copy[i].job_id, response_times[i]);
			}

			if(jobs_copy[i].before_completion < quant_value){
				prev_quant_end_time += jobs_copy[i].before_completion;
				jobs_copy[i].before_completion = 0;
			}
			else{
				jobs_copy[i].before_completion -= quant_value;
				prev_quant_end_time += quant_value;
			}
			if(jobs_copy[i].before_completion == 0){
				total_turnaround_time += (prev_quant_end_time - jobs_copy[i].starting_time);
				number_of_finished_jobs++;
			}
		}
		if(number_of_active_jobs == 0)
			prev_quant_end_time = closest_not_started_job_time;
	}
	
	for(int i = 0; i < number_of_jobs; i++){
		total_response_time += response_times[i];
	}

	average_response_time = (double) total_response_time / number_of_jobs;
	average_turnaround_time = (double) total_turnaround_time / number_of_jobs;
	printf("  Average response time: %f\n", average_response_time);
	printf("  Average turnaround time: %f\n", average_turnaround_time);
	free(jobs_copy);
	free(response_times);
}

void handle_FIFO_SJF(Job* job_list, uint32_t number_of_jobs, uint8_t use_trace){
	uint32_t time_prev_job_completed = 0;
	uint32_t total_response_time = 0;
	uint32_t total_turnaround_time = 0;
	double average_response_time = 0.0;
	double average_turnaround_time = 0.0;
	uint32_t current_response_time = 0;
	uint32_t current_turnaround_time = 0;
	for(uint32_t i = 0; i < number_of_jobs; i++){
		if(job_list[i].starting_time > time_prev_job_completed)
			current_response_time = 0;
		else
			current_response_time = time_prev_job_completed - job_list[i].starting_time;
		current_turnaround_time = current_response_time + job_list[i].lasting_time;
		if(use_trace){
			printf("  Job #%d started at %d and running for %d seconds\n", job_list[i].job_id, max(time_prev_job_completed, job_list[i].starting_time), job_list[i].lasting_time);
			printf("  Response time: %d, Turnaround time: %d\n\n", current_response_time, current_turnaround_time);
		}
		total_response_time += current_response_time;
		total_turnaround_time += current_turnaround_time;
		time_prev_job_completed = job_list[i].starting_time + job_list[i].lasting_time;
	}
	average_response_time = (double)total_response_time / number_of_jobs; 
	average_turnaround_time = (double)total_turnaround_time / number_of_jobs; 
	printf("Average response time: %f\n", average_response_time);
	printf("Average turnaround time: %f\n", average_turnaround_time);
}


void handle_STCF(Job* job_list, uint32_t number_of_jobs, uint8_t use_trace){
	Job* jobs_copy = (Job*)malloc(sizeof(Job)*number_of_jobs);
	memcpy(jobs_copy, job_list, sizeof(Job)*number_of_jobs);

	uint32_t closest_next_starting_job = UINT32_MAX;
	int closest_next_starting_job_index = -1;
	uint32_t number_of_finished_jobs = 0;
	uint32_t prev_job_pause_time = jobs_copy[0].starting_time;
	uint32_t total_response_time = 0;
	uint32_t total_turnaround_time = 0;
	double average_response_time = 0;
	double average_turnaround_time = 0;
	
	int32_t *response_times = (int32_t*)malloc(sizeof(int32_t)*number_of_jobs);

	for(uint32_t i = 0; i < number_of_jobs; i++){
		response_times[i] = -1;
	}

	uint32_t current_job_index = 0;
	uint32_t current_job_started = jobs_copy[0].starting_time;
	uint32_t current_job_lasting = 0;
	uint32_t current_job_before_complete = jobs_copy[0].before_completion;
	uint32_t next_shortest_job_before_complete = UINT32_MAX;
	uint32_t next_shortest_job_index = -1;

	while(number_of_finished_jobs != number_of_jobs){
		closest_next_starting_job = UINT32_MAX;
		closest_next_starting_job_index = -1;
		next_shortest_job_before_complete = UINT32_MAX;
		next_shortest_job_index = -1;

		if(response_times[current_job_index] == -1){
			response_times[current_job_index] = current_job_started - jobs_copy[current_job_index].starting_time;
		}

		for(uint32_t i = 0; i < number_of_jobs; i++){
			if(jobs_copy[i].before_completion == 0)
				continue;

			if(prev_job_pause_time < jobs_copy[i].starting_time){
				closest_next_starting_job = jobs_copy[i].starting_time;
				closest_next_starting_job_index = i;
				break;
			}

			if(i != current_job_index){
				if(next_shortest_job_before_complete == UINT32_MAX){
					next_shortest_job_index = i;
					next_shortest_job_before_complete = jobs_copy[i].before_completion;
				}
				else if(next_shortest_job_before_complete > jobs_copy[i].before_completion){
					next_shortest_job_index = i;
					next_shortest_job_before_complete = jobs_copy[i].before_completion;
				}
			}
		}
		if(next_shortest_job_before_complete == UINT32_MAX){
			if(closest_next_starting_job != UINT32_MAX && closest_next_starting_job < current_job_started + current_job_lasting + current_job_before_complete){
				uint32_t delta = (closest_next_starting_job - (current_job_started + current_job_lasting));
				current_job_lasting += delta;
				current_job_before_complete -= delta;
				prev_job_pause_time = closest_next_starting_job;
			}
			else if(closest_next_starting_job != UINT32_MAX){
				current_job_lasting += current_job_before_complete;
				if(use_trace){
					printf("  Job %d) Started %d, running for %d ticks (completed)\n", jobs_copy[current_job_index].job_id, current_job_started, current_job_lasting);
				}
				total_turnaround_time += (current_job_started + current_job_lasting - jobs_copy[current_job_index].starting_time);
				jobs_copy[current_job_index].before_completion = 0;
				current_job_index = closest_next_starting_job_index;
				current_job_lasting = 0;
				current_job_before_complete = jobs_copy[closest_next_starting_job_index].before_completion;
				current_job_started = closest_next_starting_job;
				prev_job_pause_time = closest_next_starting_job;
				number_of_finished_jobs++;
			}
			else{
				current_job_lasting += current_job_before_complete;
				jobs_copy[current_job_index].before_completion = 0;
				current_job_before_complete = 0;
				if(use_trace){
					printf("  Job %d) Started %d, running for %d ticks (completed)\n", jobs_copy[current_job_index].job_id, current_job_started, current_job_lasting);
				}
				total_turnaround_time += (current_job_started + current_job_lasting - jobs_copy[current_job_index].starting_time);
				number_of_finished_jobs++;
			}
		}
		else if(next_shortest_job_before_complete < current_job_before_complete){
			if(use_trace){
				printf("  Job %d) Started %d, running for %d ticks (paused)\n", jobs_copy[current_job_index].job_id, current_job_started, current_job_lasting);
			}
			jobs_copy[current_job_index].before_completion = current_job_before_complete;
			current_job_index = next_shortest_job_index;
			current_job_before_complete = next_shortest_job_before_complete;
			current_job_started += current_job_lasting;
			prev_job_pause_time = current_job_started;
			current_job_lasting = 0;
		}
		else if(next_shortest_job_before_complete >= current_job_before_complete){
			if(closest_next_starting_job != UINT32_MAX && closest_next_starting_job < current_job_started + current_job_lasting + current_job_before_complete){
				uint32_t delta = (closest_next_starting_job - (current_job_started + current_job_lasting));
				current_job_lasting += delta;
				current_job_before_complete -= delta;
				prev_job_pause_time = closest_next_starting_job;
			}
			else{
				current_job_lasting += current_job_before_complete;
				if(use_trace){
					printf("  Job %d) Started %d, running for %d ticks (completed)\n", jobs_copy[current_job_index].job_id, current_job_started, current_job_lasting);
				}
				total_turnaround_time += (current_job_started + current_job_lasting - jobs_copy[current_job_index].starting_time);
				jobs_copy[current_job_index].before_completion = 0;
				current_job_index = next_shortest_job_index;
				current_job_started += current_job_lasting;
				current_job_lasting = 0;
				current_job_before_complete = jobs_copy[next_shortest_job_index].before_completion;
				prev_job_pause_time = current_job_started;
				number_of_finished_jobs++;
			}
		}
	}

	for(int i = 0; i < number_of_jobs; i++)
		total_response_time += response_times[i];

	average_response_time = (double) total_response_time / number_of_jobs;
	average_turnaround_time = (double) total_turnaround_time / number_of_jobs;

	printf("\n  Average response time: %f ticks\n", average_response_time);
	printf("  Average turnaround time: %f ticks \n", average_turnaround_time);

	free(jobs_copy);
	free(response_times);
}


int main(int argc, char* argv[]){
	srand(time(NULL));
	if(argc == 1){
		printf("Usage: %s [OPTION] <param>\n", argv[0]);
		printf("OPTIONS:\n");
		printf("  -h\tprinting help info\n");
	}

	int opt;
	uint32_t quant_value = 5;
	uint32_t number_of_jobs = 0;
	Job* job_list = NULL;
	uint8_t use_trace =  0;
	uint8_t has_seed = 0;
	uint8_t seed = -1;
	uint8_t policy_id = UNKNOWN;

	char* restricted_char = NULL;
	while((opt = getopt(argc, argv, "htq:l:s:j:p:")) != -1){
		switch(opt){
			case 'h': {
				print_help_info();
				break;
			}
			case 'q': {
				quant_value = strtoul(optarg, &restricted_char, 10);
				if(restricted_char && *restricted_char != '\0'){
					printf("Incorrect value of quant time value: %s!\n", optarg);
					exit(1);
				}
				break;
			}
			case 'p': {
				policy_id = extract_policy(optarg);
				break;
			}
			case 's': {
				seed = strtoul(optarg, &restricted_char, 10);
				if(restricted_char && *restricted_char != '\0'){
					printf("Incorrect seed specifier: %s\n", optarg);
					exit(1);
				}
				srand(seed);
				break;
			}
			case 'l': {
				job_list = (Job*)malloc(sizeof(Job)*20);
				memset(job_list, 0, sizeof(Job)*20);
				uint32_t current_starting_time = -1;
				uint32_t current_lasting_time = -1;
				restricted_char = optarg;
				char *end_of_substring = NULL;
				char expected_char = ':';
				while(1){
					current_starting_time = strtoul(restricted_char, &end_of_substring, 10);
					if(end_of_substring == restricted_char || (end_of_substring && *end_of_substring != ':')){
						printf("Incorrect parameters for -l: %s, expected :\n", optarg);
						free(job_list);
						exit(1);
					}
					restricted_char = end_of_substring + 1;
					current_lasting_time = strtoul(restricted_char, &end_of_substring, 10);
					if(end_of_substring == restricted_char || (end_of_substring && *end_of_substring != ',') && (end_of_substring && *end_of_substring != '\0')){
						printf("Incorrect parameters for -l: %s, expected ',' or end of parameter\n", optarg);
						free(job_list);
						exit(1);
					}
					job_list[number_of_jobs].starting_time = current_starting_time;
					job_list[number_of_jobs].lasting_time = current_lasting_time;
					job_list[number_of_jobs].before_completion = current_lasting_time;
					job_list[number_of_jobs].job_id = number_of_jobs + 1;
					number_of_jobs++;
					if(end_of_substring && *end_of_substring == '\0')
						break;
					restricted_char = end_of_substring + 1;
					end_of_substring = NULL;
				}
				break;
			}
			case 'j': {
				if(job_list != NULL){
					printf("-j option is ignored, you are already specified jobs!\n");
				}
				else{
					number_of_jobs = strtoul(optarg, &restricted_char, 10);
					if(restricted_char && *restricted_char != '\0'){
						printf("Incorrect number of jobs: %s\n", optarg);
						exit(1);
					}
					job_list = (Job*)malloc(sizeof(Job)*number_of_jobs);
					for(int i = 0; i < number_of_jobs; i++){
						job_list[i].starting_time = rand() % 100 + 5;
						job_list[i].lasting_time = rand() % 100 + 5;
						job_list[i].before_completion = job_list[i].lasting_time;
						job_list[i].job_id = i+1;
					}
				}
				break;
			}
			case 't': {
				use_trace = 1;
				break;
			}
		}
	}

	if(policy_id == UNKNOWN){
		printf("Incorrect options! You need to specify scheduling policy!\n");
		if(job_list)
			free(job_list);
		exit(1);
	}

	printf("Current policy: %s\n", POLICIES_NAMES[policy_id]);
	printf("Number of scheduled jobs: %d\n", number_of_jobs);
	printf("Order, starting, lasting, and before competition times of jobs:\n");
	for(int i = 0; i < number_of_jobs; i++){
		printf("  Job № %d) Starting time = %d, Lasting time = %d, Time before competion = %d\n\n", job_list[i].job_id, job_list[i].starting_time, job_list[i].lasting_time, job_list[i].before_completion);
	}


	if(policy_id == SJF || policy_id == RR || policy_id == STCF)
		qsort(job_list, number_of_jobs, sizeof(Job), compare_with_lasting_time);
	else
		qsort(job_list, number_of_jobs, sizeof(Job), compare_only_by_starting_time);


	switch (policy_id) {
		case RR: {
			handle_RR(job_list, number_of_jobs, quant_value, use_trace);
			break;
		}
		case FIFO:
		case SJF: {
			handle_FIFO_SJF(job_list, number_of_jobs, use_trace);
			break;
		}
		case STCF: {
			handle_STCF(job_list, number_of_jobs, use_trace);
			break;
		}
	}

	free(job_list);

	return 0;
}
