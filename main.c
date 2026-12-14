#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 10
#define MAX_USERS 100

// =======================
// USER STRUCTURE
// =======================
typedef struct User {
    int id;
    char name[50];
    int friendCount;
    struct User* next;
} User;

// =======================
// FRIEND GRAPH NODE
// =======================
typedef struct FriendNode {
    int userId;
    struct FriendNode* next;
} FriendNode;

// =======================
// BST NODE (by name)
// =======================
typedef struct BSTNode {
    char name[50];
    int userId;
    struct BSTNode* left;
    struct BSTNode* right;
} BSTNode;

// =======================
// FORWARD DECLARATIONS
// =======================
User* searchUser(int id);
void  bstInsert(char name[], int userId);

// =======================
// GLOBAL STRUCTURES
// =======================
User* hashTable[TABLE_SIZE];
FriendNode* graph[MAX_USERS];   // graph[i] = adjacency list for user at index i
BSTNode* bstRoot = NULL;

User* users[MAX_USERS];         // flat array of all users (by insertion order)
int totalUsers = 0;


// ============================================================
// HASH TABLE
// ============================================================

int hashFunction(int id) {
    return id % TABLE_SIZE;
}

User* createUser(int id, char name[]) {
    User* newUser = (User*)malloc(sizeof(User));
    if (!newUser) { printf("Memory allocation failed.\n"); return NULL; }
    newUser->id = id;
    strcpy(newUser->name, name);
    newUser->friendCount = 0;
    newUser->next = NULL;
    return newUser;
}

// Returns the index in users[] for a given userId, or -1 if not found.
int getUserIndex(int id) {
    for (int i = 0; i < totalUsers; i++)
        if (users[i]->id == id) return i;
    return -1;
}

void insertUser(int id, char name[]) {
    if (totalUsers >= MAX_USERS) { printf("User limit reached.\n"); return; }

    // Check duplicate ID
    if (searchUser(id) != NULL) {
        printf("User with ID %d already exists.\n", id);
        return;
    }

    int index = hashFunction(id);
    User* newUser = createUser(id, name);
    if (!newUser) return;

    // Insert into hash table (chaining)
    newUser->next = hashTable[index];
    hashTable[index] = newUser;

    // Keep flat array and BST in sync
    users[totalUsers] = newUser;
    graph[totalUsers] = NULL;
    totalUsers++;

    // Insert into BST for name-based search
    bstInsert(name, id);

    printf("User '%s' added successfully.\n", name);
}

User* searchUser(int id) {
    int index = hashFunction(id);
    User* temp = hashTable[index];
    while (temp != NULL) {
        if (temp->id == id) return temp;
        temp = temp->next;
    }
    return NULL;
}


// ============================================================
// BST  (alphabetical by name — for name search)
// ============================================================

BSTNode* createBSTNode(char name[], int userId) {
    BSTNode* node = (BSTNode*)malloc(sizeof(BSTNode));
    if (!node) { printf("Memory allocation failed.\n"); return NULL; }
    strcpy(node->name, name);
    node->userId = userId;
    node->left = node->right = NULL;
    return node;
}

BSTNode* bstInsertNode(BSTNode* root, char name[], int userId) {
    if (root == NULL) return createBSTNode(name, userId);
    int cmp = strcmp(name, root->name);
    if (cmp < 0)
        root->left  = bstInsertNode(root->left,  name, userId);
    else if (cmp > 0)
        root->right = bstInsertNode(root->right, name, userId);
    return root;
}

void bstInsert(char name[], int userId) {
    bstRoot = bstInsertNode(bstRoot, name, userId);
}

// Binary Search on BST by name — returns userId or -1
int bstSearch(BSTNode* root, char name[]) {
    if (root == NULL) return -1;
    int cmp = strcmp(name, root->name);
    if (cmp == 0)  return root->userId;
    if (cmp < 0)   return bstSearch(root->left,  name);
    return             bstSearch(root->right, name);
}

void searchByName(char name[]) {
    int uid = bstSearch(bstRoot, name);
    if (uid == -1) {
        printf("No user found with name '%s'.\n", name);
    } else {
        User* u = searchUser(uid);
        printf("Found - ID: %d | Name: %s | Friends: %d\n",
               u->id, u->name, u->friendCount);
    }
}

void inorderBST(BSTNode* root) {
    if (root == NULL) return;
    inorderBST(root->left);
    printf("  %-30s (ID: %d)\n", root->name, root->userId);
    inorderBST(root->right);
}


// ============================================================
// GRAPH — FRIENDSHIP
// ============================================================

void addFriend(int id1, int id2) {
    int idx1 = getUserIndex(id1);
    int idx2 = getUserIndex(id2);

    if (idx1 == -1) { printf("User ID %d not found.\n", id1); return; }
    if (idx2 == -1) { printf("User ID %d not found.\n", id2); return; }
    if (idx1 == idx2) { printf("A user cannot befriend themselves.\n"); return; }

    // Check if friendship already exists
    FriendNode* check = graph[idx1];
    while (check) {
        if (check->userId == id2) { printf("Friendship already exists.\n"); return; }
        check = check->next;
    }

    // Add id2 to id1's list
    FriendNode* n1 = (FriendNode*)malloc(sizeof(FriendNode));
    n1->userId = id2;
    n1->next = graph[idx1];
    graph[idx1] = n1;

    // Add id1 to id2's list
    FriendNode* n2 = (FriendNode*)malloc(sizeof(FriendNode));
    n2->userId = id1;
    n2->next = graph[idx2];
    graph[idx2] = n2;

    users[idx1]->friendCount++;
    users[idx2]->friendCount++;

    printf("Friendship created between '%s' and '%s'.\n",
           users[idx1]->name, users[idx2]->name);
}

void displayNetwork() {
    if (totalUsers == 0) { printf("No users in the network.\n"); return; }
    printf("\n--- Network Connections ---\n");
    for (int i = 0; i < totalUsers; i++) {
        printf("%-15s -> ", users[i]->name);
        FriendNode* temp = graph[i];
        if (!temp) printf("(no friends)");
        while (temp) {
            User* friend = searchUser(temp->userId);
            if (friend) printf("%s  ", friend->name);
            temp = temp->next;
        }
        printf("\n");
    }
}


// ============================================================
// BFS (Breadth-First Search) — degree of connection
// ============================================================

void BFS(int startId) {
    int startIdx = getUserIndex(startId);
    if (startIdx == -1) { printf("User ID %d not found.\n", startId); return; }

    int visited[MAX_USERS] = {0};
    int queue[MAX_USERS];
    int front = 0, rear = 0;

    queue[rear++] = startIdx;
    visited[startIdx] = 1;

    printf("BFS from '%s': ", users[startIdx]->name);

    while (front < rear) {
        int cur = queue[front++];
        printf("%s  ", users[cur]->name);

        FriendNode* temp = graph[cur];
        while (temp) {
            int nIdx = getUserIndex(temp->userId);
            if (nIdx != -1 && !visited[nIdx]) {
                visited[nIdx] = 1;
                queue[rear++] = nIdx;
            }
            temp = temp->next;
        }
    }
    printf("\n");
}


// ============================================================
// DFS (Depth-First Search)
// ============================================================

void dfsHelper(int idx, int visited[]) {
    visited[idx] = 1;
    printf("%s  ", users[idx]->name);

    FriendNode* temp = graph[idx];
    while (temp) {
        int nIdx = getUserIndex(temp->userId);
        if (nIdx != -1 && !visited[nIdx])
            dfsHelper(nIdx, visited);
        temp = temp->next;
    }
}

void DFS(int startId) {
    int startIdx = getUserIndex(startId);
    if (startIdx == -1) { printf("User ID %d not found.\n", startId); return; }

    int visited[MAX_USERS] = {0};
    printf("DFS from '%s': ", users[startIdx]->name);
    dfsHelper(startIdx, visited);
    printf("\n");
}


// ============================================================
// QUICK SORT — Influencer Ranking (by friendCount desc)
// ============================================================

void swapUsers(User** a, User** b) {
    User* temp = *a; *a = *b; *b = temp;
}

int partition(User* arr[], int low, int high) {
    int pivot = arr[high]->friendCount;
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (arr[j]->friendCount > pivot) {
            i++;
            swapUsers(&arr[i], &arr[j]);
        }
    }
    swapUsers(&arr[i + 1], &arr[high]);
    return i + 1;
}

void quickSort(User* arr[], int low, int high) {
    if (low < high) {
        int pi = partition(arr, low, high);
        quickSort(arr, low, pi - 1);
        quickSort(arr, pi + 1, high);
    }
}

void influencerRanking() {
    if (totalUsers == 0) { printf("No users to rank.\n"); return; }

    // Sort a copy so the original index order is preserved
    User* copy[MAX_USERS];
    for (int i = 0; i < totalUsers; i++) copy[i] = users[i];
    quickSort(copy, 0, totalUsers - 1);

    printf("\n--- Influencer Ranking ---\n");
    for (int i = 0; i < totalUsers; i++)
        printf("%2d. %-20s %d friend(s)\n", i + 1, copy[i]->name, copy[i]->friendCount);
}


// ============================================================
// GREEDY ALGORITHM — Friend Recommendation
// Suggest the user with the most friends that is NOT
// already a direct friend of the target user.
// ============================================================

void recommendFriend(int id) {
    int idx = getUserIndex(id);
    if (idx == -1) { printf("User ID %d not found.\n", id); return; }

    // Build a "is already friend" lookup
    int alreadyFriend[MAX_USERS] = {0};
    alreadyFriend[idx] = 1;   // exclude self
    FriendNode* temp = graph[idx];
    while (temp) {
        int fIdx = getUserIndex(temp->userId);
        if (fIdx != -1) alreadyFriend[fIdx] = 1;
        temp = temp->next;
    }

    // Greedy: pick the non-friend with the highest friendCount
    int bestIdx = -1;
    int maxFriends = -1;
    for (int i = 0; i < totalUsers; i++) {
        if (!alreadyFriend[i] && users[i]->friendCount > maxFriends) {
            bestIdx = i;
            maxFriends = users[i]->friendCount;
        }
    }

    if (bestIdx == -1)
        printf("No friend recommendation available for '%s'.\n", users[idx]->name);
    else
        printf("Suggested friend for '%s': %s (%d friends)\n",
               users[idx]->name, users[bestIdx]->name, users[bestIdx]->friendCount);
}


// ============================================================
// MEMORY CLEANUP
// ============================================================

void freeBST(BSTNode* node) {
    if (!node) return;
    freeBST(node->left);
    freeBST(node->right);
    free(node);
}

void cleanup() {
    // Free hash table chains
    for (int i = 0; i < TABLE_SIZE; i++) {
        User* cur = hashTable[i];
        while (cur) {
            User* nxt = cur->next;
            free(cur);
            cur = nxt;
        }
        hashTable[i] = NULL;
    }
    // Free adjacency lists
    for (int i = 0; i < totalUsers; i++) {
        FriendNode* cur = graph[i];
        while (cur) {
            FriendNode* nxt = cur->next;
            free(cur);
            cur = nxt;
        }
        graph[i] = NULL;
    }
    // Free BST
    freeBST(bstRoot);
    bstRoot = NULL;
    totalUsers = 0;
}


// ============================================================
// MENU & MAIN
// ============================================================

void menu() {
    printf("\n========= SOCIAL NETWORK SYSTEM =========\n");
    printf(" 1. Add User\n");
    printf(" 2. Add Friendship\n");
    printf(" 3. Display Network\n");
    printf(" 4. Influencer Ranking\n");
    printf(" 5. BFS Connections\n");
    printf(" 6. DFS Connections\n");
    printf(" 7. Friend Recommendation\n");
    printf(" 8. Search User by Name (BST)\n");
    printf(" 9. List All Users (BST Inorder)\n");
    printf(" 0. Exit\n");
    printf("=========================================\n");
    printf("Enter choice: ");
}

int main() {
    int choice, id1, id2;
    char name[50];

    // Initialize hash table and graph to NULL
    memset(hashTable, 0, sizeof(hashTable));
    memset(graph, 0, sizeof(graph));

    while (1) {
        menu();
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');  // flush buffer
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter ID   : ");
                if (scanf("%d", &id1) != 1) { printf("Invalid ID.\n"); break; }
                printf("Enter Name : ");
                scanf("%49s", name);
                insertUser(id1, name);
                break;

            case 2:
                printf("Enter User ID 1: ");
                scanf("%d", &id1);
                printf("Enter User ID 2: ");
                scanf("%d", &id2);
                addFriend(id1, id2);
                break;

            case 3:
                displayNetwork();
                break;

            case 4:
                influencerRanking();
                break;

            case 5:
                printf("Enter Start User ID: ");
                scanf("%d", &id1);
                BFS(id1);
                break;

            case 6:
                printf("Enter Start User ID: ");
                scanf("%d", &id1);
                DFS(id1);
                break;

            case 7:
                printf("Enter User ID: ");
                scanf("%d", &id1);
                recommendFriend(id1);
                break;

            case 8:
                printf("Enter Name to search: ");
                scanf("%49s", name);
                searchByName(name);
                break;

            case 9:
                printf("\n--- All Users (Alphabetical) ---\n");
                if (bstRoot == NULL) printf("No users yet.\n");
                else inorderBST(bstRoot);
                break;

            case 0:
                cleanup();
                printf("Goodbye!\n");
                exit(0);

            default:
                printf("Invalid choice. Try again.\n");
        }
    }

    return 0;
}