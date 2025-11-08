#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include <pthread.h>
#include <unistd.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <resolv.h>
#include <arpa/nameser.h>

char *valid_char = "abcdefghijklmnopqrstuvwxyz0123456789-" ;

typedef struct {
    int thread_id;
    int total_threads;
    FILE *output_file;
    pthread_mutex_t *file_mutex;
} thread_data_t;

static int check_domain(const char *domain, res_state statp, char *nameservers, size_t ns_size) {
    unsigned char answer[512];
    int len = res_nquery(statp, domain, C_IN, T_NS, answer, sizeof(answer));
    
    if (len <= 0) return 0;
    
    nameservers[0] = '\0';
    ns_msg handle;
    if (ns_initparse(answer, len, &handle) < 0) return 0;
    
    int count = ns_msg_count(handle, ns_s_an);
    for (int i = 0; i < count; i++) {
        ns_rr rr;
        if (ns_parserr(&handle, ns_s_an, i, &rr) < 0) continue;
        if (ns_rr_type(rr) != T_NS) continue;
        
        char ns_name[256];
        if (ns_name_uncompress(ns_msg_base(handle), ns_msg_end(handle), 
                              ns_rr_rdata(rr), ns_name, sizeof(ns_name)) < 0) continue;
        
        if (strlen(nameservers) > 0) strncat(nameservers, ", ", ns_size - strlen(nameservers) - 1);
        strncat(nameservers, ns_name, ns_size - strlen(nameservers) - 1);
    }
    
    return (count > 0);
}

static void *scan_worker(void *arg) {
    thread_data_t *data = (thread_data_t *)arg;
    char domain[8]; // "xxx.com\0"
    char nameservers[1024];
    struct __res_state res_state;
    
    if (res_ninit(&res_state) != 0) {
        fprintf(stderr, "Thread %d: Failed to initialize resolver\n", data->thread_id);
        return NULL;
    }
    
    int total_domains = strlen(valid_char) * strlen(valid_char) * strlen(valid_char);
    int domains_per_thread = total_domains / (data->total_threads - 1);
    int start_index = data->thread_id * domains_per_thread;
    int end_index = MIN(total_domains, start_index + domains_per_thread);
    
    for (int i = start_index; i < end_index; i++) {
        int a = i / (strlen(valid_char) * strlen(valid_char));
        int b = (i % (strlen(valid_char) * strlen(valid_char))) / strlen(valid_char);
        int c = i % strlen(valid_char);
        
	if(valid_char[a] == '=' || valid_char[c] == '-') {
		continue ;
	}

        snprintf(domain, sizeof(domain), "%c%c%c.com", 
                valid_char[a], valid_char[b], valid_char[c]);
        
        if (check_domain(domain, &res_state, nameservers, sizeof(nameservers))) {
            pthread_mutex_lock(data->file_mutex);
            fprintf(data->output_file, "%s: %s\n", domain, nameservers);
//            fflush(data->output_file); // Decided not to flush output in order to optimize disk writes.
            pthread_mutex_unlock(data->file_mutex);
            
        } else {
            pthread_mutex_lock(data->file_mutex);
            fprintf(data->output_file, "%s: NO NS AVAILABLE\n", domain);
            fflush(data->output_file);
            pthread_mutex_unlock(data->file_mutex);
            printf("NOT Found: %s\n", domain);
	}

    }
    
    res_nclose(&res_state);
    
    return NULL;
}

int main(int argc, char *argv[]) {
    int num_threads = 4; // default
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc) {
            num_threads = atoi(argv[i + 1]);
            if (num_threads <= 0) {
                fprintf(stderr, "Invalid thread count\n");
                return 1;
            }
            i++; // skip next argument
        }
    }
    
    printf("Scanning three-letter domains with %d threads...\n", num_threads);
    
    FILE *output_file = fopen("found_domains.txt", "w");
    if (!output_file) {
        perror("Failed to open output file");
        return 1;
    }
    
    pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;
    
    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    thread_data_t *thread_data = malloc(num_threads * sizeof(thread_data_t));
    
    for (int i = 0; i < num_threads; i++) {
        thread_data[i].thread_id = i;
        thread_data[i].total_threads = num_threads;
        thread_data[i].output_file = output_file;
        thread_data[i].file_mutex = &file_mutex;
        
        if (pthread_create(&threads[i], NULL, scan_worker, &thread_data[i]) != 0) {
            perror("Failed to create thread");
            return 1;
        }
    }
    
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    fclose(output_file);
    pthread_mutex_destroy(&file_mutex);
    free(threads);
    free(thread_data);
    
    printf("Scan complete. Results saved to found_domains.txt\n");
    return 0;
}
