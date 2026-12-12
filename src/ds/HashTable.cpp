#include "HashTable.h"
#include <iostream>

HashTable::HashTable() {
    bucketCount = START_BUCKETS;
    size = 0;
    buckets = new HashNode*[bucketCount];   // freed in rehash or ~HashTable
    for (int i = 0; i < bucketCount; i++) {
        buckets[i] = nullptr;
    }
}

HashTable::~HashTable() {
    for (int i = 0; i < bucketCount; i++) {
        HashNode* current = buckets[i];
        while (current != nullptr) {
            HashNode* nextNode = current->next;   // save next before deleting current
            delete current;
            current = nextNode;
        }
    }
    delete[] buckets;
}

int HashTable::getBucket(long long key) {
    long long index = key % bucketCount;
    if (index < 0) {
        index = index + bucketCount;   // just in case, osm ids are positive
    }
    return (int) index;
}

void HashTable::insert(long long key, int value) {
    int bucket = getBucket(key);

    HashNode* current = buckets[bucket];
    while (current != nullptr) {
        if (current->key == key) {
            current->value = value;
            return;
        }
        current = current->next;
    }

    // put at front of chain: O(1), no need to walk to the end
    HashNode* node = new HashNode;   // freed in ~HashTable
    node->key = key;
    node->value = value;
    node->next = buckets[bucket];
    buckets[bucket] = node;
    size++;

    double loadFactor = (double) size / bucketCount;
    if (loadFactor > MAX_LOAD_FACTOR) {
        rehash();
    }
}

int HashTable::find(long long key) {
    int bucket = getBucket(key);

    HashNode* current = buckets[bucket];
    while (current != nullptr) {
        if (current->key == key) {
            return current->value;
        }
        current = current->next;
    }

    return -1;
}

void HashTable::rehash() {
    int newCount = bucketCount * 2;
    HashNode** newBuckets = new HashNode*[newCount];   // freed in next rehash or ~HashTable
    for (int i = 0; i < newCount; i++) {
        newBuckets[i] = nullptr;
    }

    for (int i = 0; i < bucketCount; i++) {
        HashNode* current = buckets[i];
        while (current != nullptr) {
            HashNode* nextNode = current->next;   // after we change node->next we'd lose the rest of the old chain

            long long newIndex = current->key % newCount;
            if (newIndex < 0) {
                newIndex = newIndex + newCount;
            }
            int newBucket = (int) newIndex;

            current->next = newBuckets[newBucket];
            newBuckets[newBucket] = current;

            current = nextNode;
        }
    }

    delete[] buckets;   // only the array, the nodes were moved
    buckets = newBuckets;
    bucketCount = newCount;
}

void HashTable::printStats() {
    int longestChain = 0;
    int emptyBuckets = 0;

    for (int i = 0; i < bucketCount; i++) {
        if (buckets[i] == nullptr) {
            emptyBuckets++;
        } else {
            int chainLength = 0;
            HashNode* current = buckets[i];
            while (current != nullptr) {
                chainLength++;
                current = current->next;
            }
            if (chainLength > longestChain) {
                longestChain = chainLength;
            }
        }
    }

    double loadFactor = (double) size / bucketCount;
    std::cout << "Hash table stats:" << std::endl;
    std::cout << "  Keys stored: " << size << std::endl;
    std::cout << "  Bucket count: " << bucketCount << std::endl;
    std::cout << "  Load factor: " << loadFactor << std::endl;
    std::cout << "  Longest chain: " << longestChain << std::endl;
    std::cout << "  Empty buckets: " << emptyBuckets << std::endl;
}
