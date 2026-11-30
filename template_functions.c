#include "utils.c"


// Scheduling: First Come First Served
// Parameters:
//   ready_list: pointer to the head of the ready list
//   selected: pointer to a pointer to the process selected to run
void selectFCFS(struct process **ready_list, struct process **selected) {
	// Instructions:
	// 1. Find the process in the ready list with the earliest arrival time. Recall that the ready list is sorted Newest (Head) -> Oldest (Tail).
	// 2. Remove that process from the ready list.
	// 3. Set *selected to point to that process.

	*selected = NULL;

	// nothing to select if the ready list is empty
	if (ready_list == NULL || *ready_list == NULL) {
		return;
	}

	struct process *curr = *ready_list;
	struct process *prev = NULL;

	// walk to the tail to find the earliest arriving process
	while (curr->next != NULL) {
		prev = curr;
		curr = curr->next;
	}

	// remove the selected process from the list
	if (prev != NULL) {
		prev->next = NULL;
	} else {
		// only one process in the list
		*ready_list = NULL;
	}

	*selected = curr;
}


// Scheduling: Shortest Job First
// Parameters:
//   ready_list: pointer to the head of the ready list
//   selected: pointer to a pointer to the process selected to run
void selectSJF(struct process **ready_list, struct process **selected) {
	// Instructions:
	// 1. Find the process in the ready list with the smallest burst time. If there are ties, select the one that arrived earliest (closest to the tail).
	// 2. Remove that process from the ready list.
	// 3. Set *selected to point to that process.

	*selected = NULL;

	// no process available
	if (ready_list == NULL || *ready_list == NULL) {
		return;
	}

	struct process *curr = *ready_list;
	struct process *prev = NULL;

	struct process *best = curr;
	struct process *best_prev = NULL;

	// search the whole list for the shortest remaining time
	while (curr != NULL) {
		if (curr->remaining < best->remaining ||
		   (curr->remaining == best->remaining && curr->arrival < best->arrival)) {
			best = curr;
			best_prev = prev;
		}
		prev = curr;
		curr = curr->next;
	}

	// remove the selected process from the ready list
	if (best_prev != NULL) {
		best_prev->next = best->next;
	} else {
		// selected process was at the head
		*ready_list = best->next;
	}

	best->next = NULL;
	*selected = best;
}  


// Scheduling: Round Robin
// Parameters:
//   ready_list: pointer to the head of the ready list
//   selected: pointer to a pointer to the process selected to run
//   preempted: pointer to a pointer to the just preempted process (waiting to be re-added)
//
// NOTE: The pointer in 'preempted' acts as temporary storage between function calls.
//       If a process exceeded its quantum in the previous call, it will be stored here
//       You need to added it back to the ready list before selecting the next process.
//
void selectRR(struct process **ready_list, struct process **selected, struct process **preempted) {
	// Instructions:
	// 1. If there is a preempted process, add it at the head of the ready list and clear the preempted pointer (set *preempted = NULL).
	// 2. Select the next process to run from the tail of the ready list (the one that arrived earliest).
	// 3. Remove the selected process from the ready list 
	// 4. Set *selected to point to that process.
	// 5. Check if the selected process needs to be preempted, that is, if its remaining time is greater than RR_QUANTUM. If so,
	//      a. Allocate a new process struct for the preempted continuation.
	//      b. Copy the ID and arrival time from the selected process.
	//      c. Set the new process's remaining time to: (selected's remaining - RR_QUANTUM).
	//      d. Cap the selected process's remaining time to RR_QUANTUM.
	//      e. Store the new process in *preempted (it will be added to the ready list on the next call).

	*selected = NULL;

	// put a previously preempted process back into the ready list
	if (preempted != NULL && *preempted != NULL) {
		(*preempted)->next = *ready_list;
		*ready_list = *preempted;
		*preempted = NULL;
	}

	// nothing to schedule
	if (ready_list == NULL || *ready_list == NULL) {
		return;
	}

	struct process *curr = *ready_list;
	struct process *prev = NULL;

	// select the oldest process from the tail
	while (curr->next != NULL) {
		prev = curr;
		curr = curr->next;
	}

	// remove the selected process from the ready list
	if (prev != NULL) {
		prev->next = NULL;
	} else {
		*ready_list = NULL;
	}

	curr->next = NULL;
	*selected = curr;

	// split the process if it runs longer than one quantum
	if ((*selected)->remaining > RR_QUANTUM) {
		struct process *cont = malloc(sizeof(struct process));
		if (cont == NULL) {
			return;
		}

		cont->ID = (*selected)->ID;
		cont->arrival = (*selected)->arrival;
		cont->remaining = (*selected)->remaining - RR_QUANTUM;
		cont->next = NULL;

		// limit execution to one quantum
		(*selected)->remaining = RR_QUANTUM;
		*preempted = cont;
	}
}


// Compute statistics from the execution log file
// Parameters:
//   execution_log: FILE containing the execution log (opened for reading)
//   stats: array of size 3 for storing results
//          stats[0] = average turnaround time
//          stats[1] = average wait time
//          stats[2] = total CPU idle time
// Returns:
//   Number of processes completed
int compute_stats(FILE *execution_log, float *stats) {
	// Instructions:
	// 1. Read through the execution log line by line
	// 2. Build a linked list of process_done structs to track completed processes:
	//    - For each line: if a process_done with this ID exists, update it; otherwise create one.
	//    - Each process_done node needs to store: the process ID, its arrival time, 
	//      the total number of time units it executed (burst_time), and when it completed (end_time).
	// 3. After reading the entire log, traverse the linked list to compute statistics
	// 4. Store results in the stats array and free all allocated memory for the linked list.
	// 5. Return the number of processes completed.
	
	// Hints:
	// You can use read_integer() from utils.c to parse the file (returns -1 on EOF):
	// - Call it twice to get ID and then arrival time.
	// - Empty lines (CPU idle) will give a return value of 0 on the first call.

	struct process_done *head = NULL;
	int cpu_idle = 0;
	int time = 0;

	if (execution_log == NULL || stats == NULL) {
		return 0;
	}

	while (1) {
		int id = read_integer(execution_log);

		if (id == -1) {
			break;
		}

		if (id == 0) {
			cpu_idle++;
		} else {
			int arrival = read_integer(execution_log);

			struct process_done *node = head;

			// find an existing record for this process id
			while (node != NULL && node->ID != id) {
				node = node->next;
			}

			// create a new record if this is the first occurrence
			if (node == NULL) {
				node = malloc(sizeof(struct process_done));
				if (node == NULL) {
					break;
				}
				node->ID = id;
				node->arrival = arrival;
				node->burst_time = 0;
				node->end_time = time;
				node->next = head;
				head = node;
			}

			node->burst_time++;
			node->end_time = time;
		}

		time++;
	}

	int count = 0;
	long total_turnaround = 0;
	long total_wait = 0;

	struct process_done *curr = head;
	while (curr != NULL) {
		// turnaround includes the final execution time unit
		int turnaround = curr->end_time - curr->arrival + 1;
		int wait = turnaround - curr->burst_time;

		total_turnaround += turnaround;
		total_wait += wait;
		count++;

		curr = curr->next;
	}

	stats[0] = (count > 0) ? (float) total_turnaround / count : 0.0f;
	stats[1] = (count > 0) ? (float) total_wait / count : 0.0f;
	stats[2] = (float) cpu_idle;

	// free all allocated nodes
	curr = head;
	while (curr != NULL) {
		struct process_done *next = curr->next;
		free(curr);
		curr = next;
	}

	return count;
}
