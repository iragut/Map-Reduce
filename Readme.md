# Map-Reduce

### Description:
The pogram need to process big files and return all words and they file appereance in 26 files,
one for each letter using map-reduce modela with the m mapers threads and r reducers threads.

### Implemntation:
First I read the number of the reducer, mapper threads and the file .Then
I create a queue whit all the name of the files what need to be processed from reading the first file
and a queue with all the lower case letters.Then I init the mutexes(one for the queues and one to
store the result of the mappers threads) and one barrier to syncronize so then mappers threads finish
the reducers threads start.When I start the threads simultany. The mappers threads read the files 
word by word, process it so it will be only alphabetic and lowercase, when it will be stored in a vector
of maps ,after all mappers finish the reducers start to work,they will take a letter from the queue and
combine all the words and they appereance in one map, when sort the map by the number of appereance and
read on a file for the letter is responsible.After all reducers finish, the program free the memory.

### How to start:
To start the porgram use this format:
```./tema1 <num_mappers> <num_reducers> <file_in>\n```

### References:
- https://www.geeksforgeeks.org/sorting-a-map-by-value-in-c-stl/
- https://stackoverflow.com/questions/37957080/can-i-use-2-or-more-delimiters-in-c-function-getline

