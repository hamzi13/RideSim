#ifndef RIDESIM_HASHTABLE_H
#define RIDESIM_HASHTABLE_H

struct HashNode {
    long long key;
    int value;
    HashNode* next;
};

const int START_BUCKETS = 16;
const double MAX_LOAD_FACTOR = 0.75;

class HashTable {
public:
    HashTable();
    ~HashTable();
    HashTable(const HashTable&) = delete;            // copying would free the same nodes twice
    HashTable& operator=(const HashTable&) = delete; // copying would free the same nodes twice

    void insert(long long key, int value);
    int find(long long key);
    void printStats();

private:
    HashNode** buckets;
    int bucketCount;
    int size;

    int getBucket(long long key);
    void rehash();
};

#endif //RIDESIM_HASHTABLE_H
