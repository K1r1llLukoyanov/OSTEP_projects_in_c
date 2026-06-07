#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>

#define false 0
#define true 1

enum PROCESS_STATES {
	RUNNING,
	READY,
	IO,
	FINISHED,
	NUM_OF_STATES
};

const char* STATE_NAMES[] = {
	"RUNNING",
	"READY",
	"IO",
	"FINISHED"
};

typedef struct {
	uint32_t starting_time;
	uint32_t lasting_time;
	uint32_t io_freq;
	uint32_t before_complete;
	uint32_t current_ticks;
	uint32_t before_allotment;
	enum PROCESS_STATES current_state;
} Task;


struct QueueNode{
	Task* current_task;
	struct QueueNode* prev_task;
	struct QueueNode* next_task;
};

typedef struct QueueNode QueueNode;

typedef struct {
	QueueNode* head;
	QueueNode* tail;
	uint32_t number_of_tasks;
	uint32_t allotment_time;
	uint32_t time_slice;
} Queue;


typedef struct {
	Queue* queues;
	uint32_t number_of_queues;
	uint32_t boost_time;
	uint32_t before_boost;
} MLFQ;


MLFQ* create_mlfq(uint32_t number_of_queues, uint32_t boost_time, uint32_t* time_slises, uint32_t* allotment_time){
	MLFQ* new_mlfq = (MLFQ*)malloc(sizeof(MLFQ));
	new_mlfq->number_of_queues = number_of_queues;
	new_mlfq->boost_time = boost_time;
	new_mlfq->queues = (Queue*)malloc(sizeof(Queue)*number_of_queues);
	for(uint32_t i = 0; i < number_of_queues; i++){
		new_mlfq->queues[i].allotment_time = allotment_time[i];
		new_mlfq->queues[i].time_slice = time_slises[i];
		new_mlfq->queues[i].number_of_tasks = 0;
	}
	return new_mlfq;
}


Task* create_task(uint32_t starting_time, uint32_t lasting_time, uint32_t io_freq){
	Task* new_task = (Task*)malloc(sizeof(Task));
	new_task->starting_time = starting_time;
	new_task->lasting_time = lasting_time;
	new_task->before_complete = lasting_time;
	new_task->io_freq = io_freq;
	new_task->before_allotment = 0;
	new_task->current_state = READY;
	return new_task;
}

void free_tasks(Task** tasks, uint32_t number_of_tasks){
	for(uint32_t i = 0; i < number_of_tasks; i++)
		if(tasks[i])
			free(tasks[i]);
	free(tasks);
}

void free_queue(Queue* queue){
	if(!queue)
		return;
	QueueNode* ptr = queue->head;
	QueueNode* next = NULL;
	while(ptr){
		next = ptr->next_task;
		free(ptr);
		ptr = next;
	}
}


void free_mlfq(MLFQ* mlfq){
	if(!mlfq)
		return;
	for(uint32_t i = 0; i < mlfq->number_of_queues; i++){
		free_queue(&mlfq->queues[i]);
	}
	free(mlfq->queues);
	free(mlfq);
}


void print_help_menu(const char* prog_name){
	printf("Usage: %s [OPTION] <param>\n", prog_name);
	printf("Available options:\n");
	printf("-h\tprints help menu\n\n");
	printf("-s\tspecifies seed for value generation\n\n");
	printf("-p\tenables tracing\n\n");
	printf("-l\tspecifies list of jobs: -l s1:l1:i1,s2:l2:i2,... (s - starting time, l - lasting time, i-i/o frequency)\n\n");
	printf("-A\tallotment list of all of queues (generated ramdomly if not specified)\n\n");
	printf("-j\tspecifies number of randomly generated jobs (if -l is not used)\n\n");
	printf("-Q\tspecifies time slices for each queue\n\n");
	printf("-M\tspecifies max time of randomly generated job\n\n");
	printf("-S\tspecifies job boost period\n\n");
	exit(1);
}


void print_err(const char* msg, Task** tasks, uint32_t number_of_tasks){
	write(STDERR_FILENO, msg, strlen(msg));
	free_tasks(tasks, number_of_tasks);
	exit(1);
}


int main(int argc, char* argv[]){
	if(argc == 1){
		printf("Usage: %s [OPTIONS]\n", argv[0]);
		printf("Type %s -h for help menu\n", argv[0]);
	}

	int opt;
	char *end_char;
	MLFQ* mlfq;
	uint8_t use_trace = false;
	uint32_t number_of_queues = -1;
	uint32_t number_of_tasks = -1;
	uint32_t number_of_list_items = 0;
	uint32_t boost_time = -1;
	uint32_t max_lasting_time = -1;
	uint32_t max_IO_freq = -1;

	uint32_t* time_slices = 0;
	uint32_t* allotments = 0;

	uint32_t time_slices_num = 0;

	Task** tasks = (Task**)malloc(sizeof(Task*)*20);
	for(int i = 0; i < 20; i++){
		tasks[i] = 0;
	}
	while((opt = getopt(argc, argv, "hq:Q:t:A:j:l:S:M:I:n:")) != -1){
		switch(opt){
			case 'h': {
				print_help_menu(argv[0]);
				break;
			}
			case 't': {
				use_trace = true;
				break;
			}
			case 'n': {
				number_of_queues = strtoul(optarg, &end_char, 10);
				if(!end_char || *end_char != '\0')
					print_err("Incorrect param for -j option! Should be unsigned integer > 0!\n", tasks, number_of_list_items);
			}
			case 'j': {
				max_lasting_time = strtoul(optarg, &end_char, 10);
				if(!end_char || *end_char != '\0')
					print_err("Incorrect param for -j option! Should be unsigned integer > 0!\n", tasks, number_of_list_items);
				break;
			}
			case 'S':{
				boost_time = strtoul(optarg, &end_char, 10);
				if(!end_char || *end_char != '\0')
					print_err("Incorrect param for -S option! Should be unsigned integer > 0!\n", tasks, number_of_list_items);
				break;
			}
			case 'I': {
				max_IO_freq = strtoul(optarg, &end_char, 10);
				if(!end_char || *end_char != '\0' || max_IO_freq <= 0)
					print_err("Incorrect param for -I option! Should be unsigned integer > 0!\n", tasks, number_of_list_items);
				break;
			}
			case 'l': {
				uint32_t starting_time;
				uint32_t lasting_time;
				uint32_t io_freq;
				for(;;){
					if(number_of_list_items >= 20){
						print_err("Maximum number of task list items is 20, other will be ignored!\n", tasks, number_of_list_items);
						break;
					}
					starting_time = strtoul(optarg, &end_char, 10);
					if(!end_char || *end_char != ':' || starting_time <= 0)
						print_err("Starting time in job list param for -l should be unsinged integer > 0!\n", tasks, number_of_list_items);
					lasting_time = strtoul(end_char+1, &end_char, 10);
					if(!end_char || *end_char != ':' || lasting_time <= 0)
						print_err("Starting time in job list param for -l should be unsinged integer > 0!\n", tasks, number_of_list_items);
					io_freq = strtoul(end_char+1, &end_char, 10);
					if(!end_char || (*end_char != ',' && *end_char != '\0') || io_freq < 0)
						print_err("Starting time in job list param for -l should be unsinged integer >= 0!\n", tasks, number_of_list_items);
					tasks[number_of_list_items++] = create_task(starting_time, lasting_time, io_freq);
					if(*end_char == '\0')
						break;
				}
				break;
			}
			case 'A': {
				
				break;
			}
		}
	}

	

	return 0;
}
