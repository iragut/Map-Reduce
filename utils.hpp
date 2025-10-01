#include <vector>
#include <string>
#include <queue>
#include <map>

#include <pthread.h>

using namespace std;

#define NUM_OF_MUTEXES 2
#define NUM_OF_LETTERS 26

// Struct to define the index of a file
typedef struct {
    string file_name;
    int id_file;
} file_pack;

// Sychronization struct for threads
typedef struct {
    vector<pthread_mutex_t> *mutexes;
    pthread_barrier_t *barrier;
} block_thread_utils;

// Arguments for the mapper thread
typedef struct {
    block_thread_utils *utils;
    queue<file_pack> *files;
    vector<map<string, int>> *list_of_words;
} mapper_thread_args;

// Arguments for the reducer thread
typedef struct {
    block_thread_utils *utils;
    queue<char> *letters;
    vector<map<string, int>> *list_of_words;
} reducer_thread_args;