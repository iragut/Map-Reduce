#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <queue>
#include <map>
#include <algorithm>
#include <sstream>
#include <pthread.h>

#include "utils.hpp"

using namespace std;

// Comparing function for sort a list by the appearence of the words
bool cmp(pair<string, vector<int>> a, pair<string, vector<int>> b)
{
    if (a.second.size() == b.second.size())
    {
        return a.first < b.first;
    }
    return a.second.size() > b.second.size();
}

// Remove all non-alphabetic characters from the word and make it lowercase
string modify_word(string word)
{
    size_t i;
    string new_word = "";
    for (i = 0; i < word.size(); i++)
    {
        if (isalpha(word[i]))
        {
            new_word += tolower(word[i]);
        }
    }
    return new_word;
}


void *mapper_function(void *arg)
{
    mapper_thread_args *args = (mapper_thread_args *)arg;
    vector<pthread_mutex_t> &mutexes = *args->utils->mutexes;

    file_pack file;
    ifstream processed_file;
    map<string, int> processed_words;

    string word, line;
    while (1) {
        // Take a file from the queue
        pthread_mutex_lock(&mutexes[0]);

        if (args->files->empty())
        {
            pthread_mutex_unlock(&mutexes[0]);
            break;
        }

        file = args->files->front();
        args->files->pop();
        pthread_mutex_unlock(&mutexes[0]);

        processed_file.open(file.file_name);
        processed_words.clear();

        // Process the file and add the words in map
        while (getline(processed_file, line))
        {
            istringstream iss(line);
            while (getline(iss, word, ' '))
            {
                word = modify_word(word);
                if (word.size() > 0)
                {
                    if (processed_words.find(word) == processed_words.end())
                    {
                        processed_words[word] = file.id_file;
                    }
                }
            }
        }
        processed_file.close();

        // Save the processed words to the final list
        pthread_mutex_lock(&mutexes[1]);
        vector<map<string, int>> &list_of_words = *args->list_of_words;
        list_of_words[file.id_file - 1] = processed_words;
        args->list_of_words = &list_of_words;
        pthread_mutex_unlock(&mutexes[1]);
    }

    pthread_barrier_wait(args->utils->barrier);
    return NULL;
}

void *reducer_function(void *arg)
{
    reducer_thread_args *args = (reducer_thread_args *)arg;
    vector<pthread_mutex_t> &mutexes = *args->utils->mutexes;
    vector<map<string, int>> &list_of_words = *args->list_of_words;

    pthread_barrier_wait(args->utils->barrier);

    char letter;
    size_t i, j;
    ofstream out_file;

    while (1)
    {
        // Take a letter from the queue
        pthread_mutex_lock(&mutexes[0]);
        if (args->letters->empty())
        {
            pthread_mutex_unlock(&mutexes[0]);
            break;
        }

        letter = args->letters->front();
        args->letters->pop();
        pthread_mutex_unlock(&mutexes[0]);

        map<string, vector<int>> map_list;
        vector<pair<string, vector<int>>> final_list;

        // Unite the words and the appearence of them in a single map
        // for the letter extracted from the queue
        for (i = 0; i < list_of_words.size(); i++)
        {
            for (auto &word : list_of_words[i])
            {
                if (word.first[0] == letter)
                {   
                    if (map_list.find(word.first) == map_list.end())
                    {
                        vector<int> file_ids;
                        file_ids.push_back(word.second);
                        map_list[word.first] = file_ids;
                    }
                    else
                    {
                        map_list[word.first].push_back(word.second);
                    }
                }
            }
        }

        // Convert the map to a vector and sort it by the cmp function
        for (auto &word : map_list)
        {
            final_list.push_back(word);
        }

        sort(final_list.begin(), final_list.end(), cmp);

        // Write the list on a file
        out_file.open(string(1, letter) + ".txt");
        for (i = 0; i < final_list.size(); i++)
        {
            out_file << final_list[i].first << ":[";
            for (j = 0; j < final_list[i].second.size(); j++)
            {   
                if (j == final_list[i].second.size() - 1)
                {
                    out_file << final_list[i].second[j];
                    break;
                }
                out_file << final_list[i].second[j] << " ";
            }
            out_file << "]\n";
        }
        
        out_file.close();
    }


    return NULL;
}



int main(int argc, char **argv)
{
    if (argc != 4)
    {
        cout << "The format is:./tema1 <num_mappers> <num_reducers> <file_in>\n";
        return -1;
    }

    ifstream file_in;

    int i;
    int num_of_files;
    int num_of_mappers_threads = atoi(argv[1]);
    int num_of_reducers_threads = atoi(argv[2]);
    int num_of_threads = num_of_mappers_threads + num_of_reducers_threads;

    string line;
    pthread_barrier_t barrier;

    queue<char> letters;
    queue<file_pack> files;
    vector<pthread_t> threads(num_of_threads);
    vector<pthread_mutex_t> mutexes(NUM_OF_MUTEXES);
    vector<mapper_thread_args> mapper_args(num_of_mappers_threads);
    vector<reducer_thread_args> reducer_args(num_of_reducers_threads);

    file_in.open(argv[3]);
    file_in >> line;

    num_of_files = stoi(line);
    vector<map<string, int>> list_of_words(num_of_files);

    // Create the queue with the letters
    for (i = 0; i < NUM_OF_LETTERS; i++)
    {
        letters.push(97 + i);
    }

    // Create the queue with the files and their indexes
    for (i = 0; i < num_of_files; i++)
    {
        file_pack file;
        file.id_file = i + 1;
        file_in >> file.file_name;
        files.push(file);
    }
    file_in.close();

    // Initialize the synchronization utils
    for (i = 0; i < NUM_OF_MUTEXES; i++)
    {
        pthread_mutex_init(&mutexes[i], NULL);
    }

    pthread_barrier_init(&barrier, NULL, num_of_threads);

    // Create the threads for the mappers and reducers
    for (i = 0; i < num_of_threads; i++)
    {   
        block_thread_utils utils;
        utils.mutexes = &mutexes;
        utils.barrier = &barrier;

        if (i < num_of_mappers_threads)
        {   
            mapper_args[i].utils = &utils;
            mapper_args[i].files = &files;
            mapper_args[i].list_of_words = &list_of_words;

            pthread_create(&threads[i], NULL, mapper_function, &mapper_args[i]);
        }
        else
        {   
            int index = i - num_of_mappers_threads;

            reducer_args[index].utils = &utils;
            reducer_args[index].letters = &letters;
            reducer_args[index].list_of_words = &list_of_words;

            pthread_create(&threads[i], NULL, reducer_function, &reducer_args[index]);
        }
    }

    // Wait for the threads to finish and clean the memory
    for (i = 0; i < num_of_threads; i++)
    {
        pthread_join(threads[i], NULL);
    }

    for (i = 0; i < NUM_OF_MUTEXES; i++)
    {
        pthread_mutex_destroy(&mutexes[i]);
    }

    pthread_barrier_destroy(&barrier);
    return 0;
}