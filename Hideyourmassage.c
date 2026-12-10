/* =================================================================================
   HIDE YOUR MESSAGE PRO
   Multi-User Huffman Coding Message Compression & Secure Communication Simulator
   -----------------------------------------------------------------------------
   Single-file ANSI C (C11/C17) Windows/Linux console application.
   Algorithms Lab Project

   MODULE MAP (all in this file, clearly separated by banners):
     [1]  CONFIG & DATA STRUCTURES
     [2]  PLATFORM / UTILITY LAYER            (utils.c equivalent)
     [3]  UI / RENDERING LAYER                 (ui.c equivalent)
     [4]  ANIMATION LAYER                      (animation.c equivalent)
     [5]  FILE PERSISTENCE LAYER               (file.c equivalent)
     [6]  MIN-HEAP                             (heap.c equivalent)
     [7]  HUFFMAN CODING ENGINE                (huffman.c / tree.c equivalent)
     [8]  AUTH / LOGIN                         (login.c equivalent)
     [9]  SEARCH & SORT                        (search.c / sort.c equivalent)
     [10] SENDER PORTAL                        (sender.c equivalent)
     [11] RECEIVER PORTAL                      (receiver.c equivalent)
     [12] ADMIN PORTAL                         (admin.c equivalent)
     [13] HISTORY / STATS                      (history.c equivalent)
     [14] FUTURE ONLINE IMPLEMENTATION MODULE
     [15] HELP / ABOUT
     [16] MAIN ENTRY POINT
   ================================================================================= */

#if !defined(_WIN32) && !defined(_DEFAULT_SOURCE)
    #define _DEFAULT_SOURCE
#endif
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
    #define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

#ifdef _WIN32
    #include <windows.h>
    #include <conio.h>
    #include <direct.h>
#else
    #include <unistd.h>
    #include <termios.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <strings.h>
#endif

#ifdef _WIN32
    #define strcasecmp _stricmp
#endif

/* =================================================================================
   [1] CONFIG & DATA STRUCTURES
   ================================================================================= */

#define APP_NAME        "HIDE YOUR MESSAGE Pro"
#define APP_SUBTITLE    "Multi-User Compression & Secure Communication"
#define APP_VERSION     "v1.0.0"
#define APP_DEVELOPER   "Tasin/Sammu/Rafi/Mugdho/Rudro"
#define APP_COURSE      "CSE 214 - Algorithms Lab"
#define APP_DEPARTMENT  "Department of Computer Science And Engineering"

#define MAX_NAME        50
#define MAX_USERNAME    30
#define MAX_PASSWORD    30
#define MAX_PHONE       20
#define MAX_EMAIL       50
#define MAX_DEPT        30
#define MAX_DATE        24

#define MAX_USERS       100
#define MAX_MESSAGES    300
#define MAX_MSG_LEN     500
#define MAX_CODE_LEN    300
#define MAX_ENCODED_LEN 20000
#define MAX_TREE_NODES  600

#define FILE_ADMIN      "admin.dat"
#define FILE_SENDERS    "senders.dat"
#define FILE_RECEIVERS  "receivers.dat"
#define FILE_MESSAGES   "messages.dat"
#define FILE_HISTORY    "history.dat"
#define FILE_SETTINGS   "settings.dat"
#define BACKUP_DIR      "backup"

/* ---- Premium Green + White theme (ANSI escape codes) ---- */
#define CLR_RESET   "\x1b[0m"
#define CLR_BOLD    "\x1b[1m"
#define CLR_DIM     "\x1b[2m"
#define CLR_GREEN   "\x1b[32m"
#define CLR_BGREEN  "\x1b[92m"
#define CLR_WHITE   "\x1b[97m"
#define CLR_YELLOW  "\x1b[33m"
#define CLR_RED     "\x1b[31m"
#define CLR_CYAN    "\x1b[36m"

typedef struct {
    int  id;
    char name[MAX_NAME];
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    char phone[MAX_PHONE];
    char email[MAX_EMAIL];
    char department[MAX_DEPT];
    int  status;                 /* 1 = active, 0 = inactive */
    char createdDate[MAX_DATE];
    int  messagesSent;
    int  messagesReceived;
    double avgCompression;
} User;

typedef struct {
    int  id;
    char senderUsername[MAX_USERNAME];
    char receiverUsername[MAX_USERNAME];
    char originalText[MAX_MSG_LEN];
    char encodedBits[MAX_ENCODED_LEN];
    char codes[256][MAX_CODE_LEN];
    int  freq[256];
    int  uniqueChars;
    int  originalBits;
    int  compressedBits;
    double ratio;
    char timestamp[MAX_DATE];
    int  isRead;
} Message;

typedef struct {
    char password[MAX_PASSWORD];
} Admin;

typedef struct HuffNode {
    unsigned char ch;
    int isLeaf;
    int freq;
    struct HuffNode *left, *right;
} HuffNode;

typedef struct {
    HuffNode *data[MAX_TREE_NODES];
    int size;
} MinHeap;

typedef enum { F_ID, F_NAME, F_PHONE, F_DEPT, F_USERNAME, F_STATUS } UserField;

/* ================= GLOBAL STATE ================= */
static User    senders[MAX_USERS];
static int     senderCount = 0;
static User    receivers[MAX_USERS];
static int     receiverCount = 0;
static Message messages[MAX_MESSAGES];
static int     messageCount = 0;
static Admin   sysAdmin;

/* =================================================================================
   FORWARD DECLARATIONS
   ================================================================================= */
void enableAnsi(void);
void clearScreen(void);
void sleepMs(int ms);
void pressEnter(void);
void readLine(char *buf, int size);
int  getIntInRange(const char *prompt, int lo, int hi);
void getPassword(const char *prompt, char *buf, int size);
void getCurrentTimestamp(char *buf, int size);
void toLowerStr(char *dest, const char *src);
int  strContainsCI(const char *haystack, const char *needle);

void printHeader(const char *title);
void printSubHeader(const char *title);
void printUserTableHeader(void);
void printUserRow(const User *u);
void printUserTableFooter(void);

void showProgressBar(const char *label, int steps, int delayMs);
void typeText(const char *text, int delayMs);
void showSplash(void);
void showTransferAnimation(void);

int  loadAllData(void);
void saveAllData(void);
void seedDefaultData(void);

void heapInit(MinHeap *h);
void heapPush(MinHeap *h, HuffNode *node);
HuffNode *heapPop(MinHeap *h);

void buildFrequencyTable(const char *text, int freq[256], int *uniqueOut);
HuffNode *buildHuffmanTree(int freq[256]);
void generateCodes(HuffNode *node, char *code, int depth, char codes[256][MAX_CODE_LEN]);
void printHuffmanTree(HuffNode *node, char *prefix, int isLast, int isRoot);
int  encodeText(const char *text, char codes[256][MAX_CODE_LEN], char *out, int outCap);
HuffNode *buildDecodeTreeFromCodes(char codes[256][MAX_CODE_LEN]);
int  decodeText(HuffNode *root, const char *bits, int originalLen, char *out, int outCap);
void freeHuffTree(HuffNode *node);

int  findUserByUsername(User *arr, int count, const char *username);
int  findUserById(User *arr, int count, int id);
int  loginUser(User *arr, int count, const char *roleLabel);
int  adminLogin(void);

void searchUsers(User *arr, int count, UserField field, const char *query);
void sortUsers(User *arr, int count, int mode);

void showDirectory(User *arr, int count, int allowMessaging, const char *selfUsername);

void senderDashboard(int selfIdx);
void composeMessage(int selfIdx);
void viewSentHistory(int selfIdx);
void viewCompressionStats(int selfIdx);
void viewProfile(User *u);
void changePasswordUser(User *arr, int idx);

void receiverDashboard(int selfIdx);
void viewInbox(int selfIdx);
void openMessageFlow(int selfIdx);
void viewReceivedHistory(int selfIdx);

void adminDashboard(void);
void manageUsers(User *arr, int *count, const char *roleName);
void createUserFlow(User *arr, int *count, const char *roleName);
void editUserFlow(User *arr, int count);
void deleteUserFlow(User *arr, int *count);
void resetPasswordFlow(User *arr, int count);
void toggleStatusFlow(User *arr, int count);
void systemStatistics(void);
void messageLogs(void);
void backupData(void);
void restoreData(void);
void exportReport(void);

void futureOnlineImplementation(void);
void helpScreen(void);
void aboutScreen(void);

/* =================================================================================
   [2] PLATFORM / UTILITY LAYER
   ================================================================================= */

void enableAnsi(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &mode)) {
        SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void clearScreen(void) {
    printf("\x1b[2J\x1b[H");
    fflush(stdout);
}

void sleepMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void pressEnter(void) {
    printf(CLR_DIM "\n  Press ENTER to continue..." CLR_RESET);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* flush */ }
}

void readLine(char *buf, int size) {
    if (fgets(buf, size, stdin)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        } else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { /* flush overflow */ }
        }
    } else {
        buf[0] = '\0';
    }
}

int getIntInRange(const char *prompt, int lo, int hi) {
    char line[64];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (feof(stdin)) return lo; /* no more input available (e.g. redirected stream ended) */
        readLine(line, sizeof(line));
        if (feof(stdin) && line[0] == '\0') return lo;
        char *endptr;
        long val = strtol(line, &endptr, 10);
        if (endptr != line && *endptr == '\0' && val >= lo && val <= hi) {
            return (int)val;
        }
        printf(CLR_RED "  Invalid input. Enter a number between %d and %d.\n" CLR_RESET, lo, hi);
    }
}

#ifdef _WIN32
void getPassword(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    int i = 0, c;
    while ((c = _getch()) != '\r' && c != '\n' && c != EOF && i < size - 1) {
        if (c == 8) {
            if (i > 0) { i--; printf("\b \b"); fflush(stdout); }
        } else {
            buf[i++] = (char)c;
            printf("*");
            fflush(stdout);
        }
    }
    buf[i] = '\0';
    printf("\n");
}
#else
void getPassword(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    fflush(stdout);

    if (!isatty(STDIN_FILENO)) {
        /* Not an interactive terminal (e.g. piped/redirected input) - fall back
           to a plain line read so the program still works in that context. */
        readLine(buf, size);
        return;
    }

    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= (tcflag_t)~(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    int i = 0, c;
    while ((c = getchar()) != '\n' && c != EOF && i < size - 1) {
        if (c == 127 || c == 8) {
            if (i > 0) { i--; printf("\b \b"); fflush(stdout); }
        } else {
            buf[i++] = (char)c;
            printf("*");
            fflush(stdout);
        }
    }
    buf[i] = '\0';
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
}
#endif

void getCurrentTimestamp(char *buf, int size) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    strftime(buf, (size_t)size, "%Y-%m-%d %H:%M", lt);
}

void toLowerStr(char *dest, const char *src) {
    int i = 0;
    for (; src[i]; i++) dest[i] = (char)tolower((unsigned char)src[i]);
    dest[i] = '\0';
}

int strContainsCI(const char *haystack, const char *needle) {
    char h[256], n[256];
    toLowerStr(h, haystack);
    toLowerStr(n, needle);
    return strstr(h, n) != NULL;
}

/* =================================================================================
   [3] UI / RENDERING LAYER
   ================================================================================= */

#define BOX_WIDTH 76

void printHeader(const char *title) {
    int width = BOX_WIDTH;
    printf("\n" CLR_GREEN "╔");
    for (int i = 0; i < width; i++) printf("═");
    printf("╗\n║");
    int len = (int)strlen(title);
    int pad = (width - len) / 2;
    if (pad < 0) pad = 0;
    printf(CLR_RESET CLR_BOLD CLR_WHITE);
    for (int i = 0; i < pad; i++) printf(" ");
    printf("%s", title);
    for (int i = 0; i < width - len - pad; i++) printf(" ");
    printf(CLR_RESET CLR_GREEN "║\n╚");
    for (int i = 0; i < width; i++) printf("═");
    printf("╝" CLR_RESET "\n");
}

void printSubHeader(const char *title) {
    printf(CLR_GREEN "\n┌─ " CLR_BGREEN CLR_BOLD "%s" CLR_RESET CLR_GREEN " ", title);
    int len = (int)strlen(title);
    int dashes = BOX_WIDTH - len - 4;
    if (dashes < 0) dashes = 0;
    for (int i = 0; i < dashes; i++) printf("─");
    printf("┐\n" CLR_RESET);
}

void printUserTableHeader(void) {
    printf(CLR_GREEN "┌──────┬────────────────────┬────────────────┬────────────────┬───────────┐\n" CLR_RESET);
    printf(CLR_GREEN "│" CLR_BOLD CLR_WHITE " %-4s " CLR_RESET CLR_GREEN "│" CLR_BOLD CLR_WHITE " %-18s " CLR_RESET
           CLR_GREEN "│" CLR_BOLD CLR_WHITE " %-14s " CLR_RESET CLR_GREEN "│" CLR_BOLD CLR_WHITE " %-14s " CLR_RESET
           CLR_GREEN "│" CLR_BOLD CLR_WHITE " %-9s " CLR_RESET CLR_GREEN "│\n" CLR_RESET,
           "ID", "Name", "Phone", "Department", "Status");
    printf(CLR_GREEN "├──────┼────────────────────┼────────────────┼────────────────┼───────────┤\n" CLR_RESET);
}

void printUserRow(const User *u) {
    printf(CLR_GREEN "│" CLR_RESET " %-4d " CLR_GREEN "│" CLR_RESET " %-18.18s " CLR_GREEN "│" CLR_RESET
           " %-14.14s " CLR_GREEN "│" CLR_RESET " %-14.14s " CLR_GREEN "│" CLR_RESET " %s%-9s%s "
           CLR_GREEN "│\n" CLR_RESET,
           u->id, u->name, u->phone, u->department,
           u->status ? CLR_BGREEN : CLR_RED,
           u->status ? "Active" : "Inactive",
           CLR_RESET);
}

void printUserTableFooter(void) {
    printf(CLR_GREEN "└──────┴────────────────────┴────────────────┴────────────────┴───────────┘\n" CLR_RESET);
}

/* =================================================================================
   [4] ANIMATION LAYER
   ================================================================================= */

void showProgressBar(const char *label, int steps, int delayMs) {
    printf("\n  " CLR_WHITE "%s" CLR_RESET "\n  ", label);
    for (int i = 1; i <= steps; i++) {
        printf("\r  " CLR_GREEN "[" CLR_RESET);
        int filled = (i * 30) / steps;
        for (int j = 0; j < 30; j++) {
            if (j < filled) printf(CLR_BGREEN "█" CLR_RESET);
            else printf(" ");
        }
        printf(CLR_GREEN "]" CLR_RESET " %3d%%", (i * 100) / steps);
        fflush(stdout);
        sleepMs(delayMs);
    }
    printf("\n");
}

void typeText(const char *text, int delayMs) {
    for (size_t i = 0; i < strlen(text); i++) {
        putchar(text[i]);
        fflush(stdout);
        sleepMs(delayMs);
    }
    printf("\n");
}

void showSplash(void) {
    clearScreen();
    printf("\n");
    printf(CLR_BGREEN CLR_BOLD);
    printf("      ██╗  ██╗██╗   ██╗███╗   ███╗    ██████╗ ██████╗  ██████╗ \n");
    printf("      ██║  ██║╚██╗ ██╔╝████╗ ████║    ██╔══██╗██╔══██╗██╔═══██╗\n");
    printf("      ███████║ ╚████╔╝ ██╔████╔██║    ██████╔╝██████╔╝██║   ██║\n");
    printf("      ██╔══██║  ╚██╔╝  ██║╚██╔╝██║    ██╔═══╝ ██╔══██╗██║   ██║\n");
    printf("      ██║  ██║   ██║   ██║ ╚═╝ ██║    ██║     ██║  ██║╚██████╔╝\n");
    printf("      ╚═╝  ╚═╝   ╚═╝   ╚═╝     ╚═╝    ╚═╝     ╚═╝  ╚═╝ ╚═════╝ \n");
    printf(CLR_RESET "\n");
    printHeader(APP_NAME);
    printf("\n  " CLR_WHITE "%s" CLR_RESET "\n\n", APP_SUBTITLE);
    printf("  " CLR_GREEN "Version    :" CLR_RESET " %s\n", APP_VERSION);
    printf("  " CLR_GREEN "Developer  :" CLR_RESET " %s\n", APP_DEVELOPER);
    printf("  " CLR_GREEN "Course     :" CLR_RESET " %s\n", APP_COURSE);
    printf("  " CLR_GREEN "Department :" CLR_RESET " %s\n", APP_DEPARTMENT);
    showProgressBar("Loading System...", 24, 45);
    printf(CLR_BGREEN "\n  System Ready.\n" CLR_RESET);
    printf("\n");
printf(CLR_YELLOW "  Press any key to continue..." CLR_RESET);
getch();          // Wait for user

// Optional: clear the key from the next screen
clearScreen();
}

void showTransferAnimation(void) {
    printf("\n");
    showProgressBar("Preparing message...", 10, 40);
    showProgressBar("Generating Huffman Tree...", 14, 40);
    showProgressBar("Compressing data...", 18, 35);
    showProgressBar("Sending to receiver...", 20, 35);
    printf(CLR_BGREEN CLR_BOLD "\n  Transfer Complete. Receiver Inbox Updated.\n" CLR_RESET);
}

/* =================================================================================
   [6] MIN-HEAP  (priority queue by frequency, ascending)
   Time Complexity: push/pop O(log n), build O(n log n)
   ================================================================================= */

void heapInit(MinHeap *h) { h->size = 0; }

static void heapSwap(HuffNode **a, HuffNode **b) {
    HuffNode *t = *a; *a = *b; *b = t;
}

void heapPush(MinHeap *h, HuffNode *node) {
    if (h->size >= MAX_TREE_NODES) return;
    int i = h->size++;
    h->data[i] = node;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent]->freq <= h->data[i]->freq) break;
        heapSwap(&h->data[parent], &h->data[i]);
        i = parent;
    }
}

HuffNode *heapPop(MinHeap *h) {
    if (h->size == 0) return NULL;
    HuffNode *top = h->data[0];
    h->data[0] = h->data[--h->size];
    int i = 0;
    while (1) {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < h->size && h->data[l]->freq < h->data[smallest]->freq) smallest = l;
        if (r < h->size && h->data[r]->freq < h->data[smallest]->freq) smallest = r;
        if (smallest == i) break;
        heapSwap(&h->data[i], &h->data[smallest]);
        i = smallest;
    }
    return top;
}

/* =================================================================================
   [7] HUFFMAN CODING ENGINE
   ================================================================================= */

/* Frequency Table: O(n) where n = message length */
void buildFrequencyTable(const char *text, int freq[256], int *uniqueOut) {
    memset(freq, 0, 256 * sizeof(int));
    int unique = 0;
    for (size_t i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        if (freq[c] == 0) unique++;
        freq[c]++;
    }
    *uniqueOut = unique;
}

/* Build Tree: O(k log k) where k = unique characters */
HuffNode *buildHuffmanTree(int freq[256]) {
    MinHeap heap;
    heapInit(&heap);

    for (int c = 0; c < 256; c++) {
        if (freq[c] > 0) {
            HuffNode *leaf = (HuffNode *)malloc(sizeof(HuffNode));
            leaf->ch = (unsigned char)c;
            leaf->isLeaf = 1;
            leaf->freq = freq[c];
            leaf->left = leaf->right = NULL;
            heapPush(&heap, leaf);
        }
    }

    if (heap.size == 0) return NULL;

    while (heap.size > 1) {
        HuffNode *a = heapPop(&heap);
        HuffNode *b = heapPop(&heap);
        HuffNode *parent = (HuffNode *)malloc(sizeof(HuffNode));
        parent->ch = 0;
        parent->isLeaf = 0;
        parent->freq = a->freq + b->freq;
        parent->left = a;
        parent->right = b;
        heapPush(&heap, parent);
    }
    return heapPop(&heap);
}

/* Generate Codes: O(k) traversal over tree with k leaves */
void generateCodes(HuffNode *node, char *code, int depth, char codes[256][MAX_CODE_LEN]) {
    if (!node) return;
    if (node->isLeaf) {
        if (depth == 0) {
            codes[node->ch][0] = '0';
            codes[node->ch][1] = '\0';
        } else {
            code[depth] = '\0';
            strncpy(codes[node->ch], code, MAX_CODE_LEN - 1);
            codes[node->ch][MAX_CODE_LEN - 1] = '\0';
        }
        return;
    }
    if (depth < MAX_CODE_LEN - 2) {
        code[depth] = '0';
        generateCodes(node->left, code, depth + 1, codes);
        code[depth] = '1';
        generateCodes(node->right, code, depth + 1, codes);
    }
}

static const char *charLabel(unsigned char c, char *buf) {
    if (c == ' ') { strcpy(buf, "'SPACE'"); return buf; }
    if (c == '\n') { strcpy(buf, "'\\n'"); return buf; }
    if (c == '\t') { strcpy(buf, "'\\t'"); return buf; }
    if (isprint(c)) { sprintf(buf, "'%c'", c); return buf; }
    sprintf(buf, "[0x%02X]", c);
    return buf;
}

/* Beautiful ASCII tree printer using Unicode box-drawing characters */
void printHuffmanTree(HuffNode *node, char *prefix, int isLast, int isRoot) {
    if (!node) return;
    char lbl[16];
    printf("%s", prefix);
    if (!isRoot) {
        printf(CLR_GREEN "%s" CLR_RESET, isLast ? "└── " : "├── ");
    }
    if (node->isLeaf) {
        printf(CLR_BGREEN "%s" CLR_RESET " " CLR_DIM "(freq=%d)" CLR_RESET "\n", charLabel(node->ch, lbl), node->freq);
    } else {
        printf(CLR_WHITE "●" CLR_RESET " " CLR_DIM "(freq=%d)" CLR_RESET "\n", node->freq);
        char newPrefix[512];
        snprintf(newPrefix, sizeof(newPrefix), "%s%s", prefix, isRoot ? "" : (isLast ? "    " : CLR_GREEN "│   " CLR_RESET));
        printHuffmanTree(node->left, newPrefix, node->right == NULL, 0);
        printHuffmanTree(node->right, newPrefix, 1, 0);
    }
}

/* Encode: O(n) */
int encodeText(const char *text, char codes[256][MAX_CODE_LEN], char *out, int outCap) {
    int pos = 0;
    for (size_t i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        int clen = (int)strlen(codes[c]);
        if (pos + clen >= outCap - 1) {
            out[pos] = '\0';
            return 0; /* buffer would overflow: message too complex for demo buffer */
        }
        memcpy(out + pos, codes[c], (size_t)clen);
        pos += clen;
    }
    out[pos] = '\0';
    return 1;
}

/* Rebuild a decode-tree from a transmitted code table (as done in real systems,
   the code table / tree is sent alongside the compressed payload). O(k * L). */
HuffNode *buildDecodeTreeFromCodes(char codes[256][MAX_CODE_LEN]) {
    HuffNode *root = (HuffNode *)calloc(1, sizeof(HuffNode));
    root->isLeaf = 0;
    for (int c = 0; c < 256; c++) {
        if (codes[c][0] == '\0') continue;
        HuffNode *cur = root;
        for (int i = 0; codes[c][i] != '\0'; i++) {
            if (codes[c][i] == '0') {
                if (!cur->left) {
                    cur->left = (HuffNode *)calloc(1, sizeof(HuffNode));
                }
                cur = cur->left;
            } else {
                if (!cur->right) {
                    cur->right = (HuffNode *)calloc(1, sizeof(HuffNode));
                }
                cur = cur->right;
            }
        }
        cur->isLeaf = 1;
        cur->ch = (unsigned char)c;
    }
    return root;
}

/* Decode: O(m) where m = number of encoded bits */
int decodeText(HuffNode *root, const char *bits, int originalLen, char *out, int outCap) {
    if (!root) { out[0] = '\0'; return 0; }
    HuffNode *cur = root;
    int outPos = 0;
    for (size_t i = 0; bits[i] != '\0' && outPos < originalLen && outPos < outCap - 1; i++) {
        cur = (bits[i] == '0') ? cur->left : cur->right;
        if (!cur) return 0; /* corrupted stream */
        if (cur->isLeaf) {
            out[outPos++] = (char)cur->ch;
            cur = root;
        }
    }
    out[outPos] = '\0';
    return (outPos == originalLen);
}

void freeHuffTree(HuffNode *node) {
    if (!node) return;
    freeHuffTree(node->left);
    freeHuffTree(node->right);
    free(node);
}

/* =================================================================================
   [5] FILE PERSISTENCE LAYER
   ================================================================================= */

static void createDirIfMissing(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

static int loadArray(const char *filename, void *arr, size_t elemSize, int *count, int maxCount) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) { *count = 0; return 0; }
    int n = 0;
    if (fread(&n, sizeof(int), 1, fp) != 1 || n < 0 || n > maxCount) {
        fclose(fp);
        *count = 0;
        return -1; /* corrupted file */
    }
    size_t read = fread(arr, elemSize, (size_t)n, fp);
    fclose(fp);
    if ((int)read != n) { *count = 0; return -1; }
    *count = n;
    return 1;
}

static void saveArray(const char *filename, void *arr, size_t elemSize, int count) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) return;
    fwrite(&count, sizeof(int), 1, fp);
    fwrite(arr, elemSize, (size_t)count, fp);
    fclose(fp);
}

int loadAllData(void) {
    int corrupted = 0;
    if (loadArray(FILE_SENDERS, senders, sizeof(User), &senderCount, MAX_USERS) < 0) corrupted = 1;
    if (loadArray(FILE_RECEIVERS, receivers, sizeof(User), &receiverCount, MAX_USERS) < 0) corrupted = 1;
    if (loadArray(FILE_MESSAGES, messages, sizeof(Message), &messageCount, MAX_MESSAGES) < 0) corrupted = 1;

    FILE *fp = fopen(FILE_ADMIN, "rb");
    if (fp) {
        if (fread(&sysAdmin, sizeof(Admin), 1, fp) != 1) corrupted = 1;
        fclose(fp);
    } else {
        strcpy(sysAdmin.password, "admin123");
    }

    /* history.dat and settings.dat are maintained as companion logs */
    fp = fopen(FILE_SETTINGS, "rb");
    if (fp) fclose(fp);
    else { fp = fopen(FILE_SETTINGS, "wb"); if (fp) fclose(fp); }

    if (senderCount == 0 && receiverCount == 0 && messageCount == 0) {
        seedDefaultData();
    }
    return corrupted;
}

void saveAllData(void) {
    saveArray(FILE_SENDERS, senders, sizeof(User), senderCount);
    saveArray(FILE_RECEIVERS, receivers, sizeof(User), receiverCount);
    saveArray(FILE_MESSAGES, messages, sizeof(Message), messageCount);
    saveArray(FILE_HISTORY, messages, sizeof(Message), messageCount); /* log mirror */

    FILE *fp = fopen(FILE_ADMIN, "wb");
    if (fp) { fwrite(&sysAdmin, sizeof(Admin), 1, fp); fclose(fp); }
}

void seedDefaultData(void) {
    strcpy(sysAdmin.password, "admin123");

    char now[MAX_DATE];
    getCurrentTimestamp(now, sizeof(now));

    User s1 = {0};
    s1.id = 1;
    strcpy(s1.name, "Alice Rahman");  //From here there are password and details
    strcpy(s1.username, "alice");     //sender login
    strcpy(s1.password, "alice123");
    strcpy(s1.phone, "01710000001");
    strcpy(s1.email, "alice@corp.com");
    strcpy(s1.department, "Sales");
    s1.status = 1;
    strcpy(s1.createdDate, now);
    senders[senderCount++] = s1;

    User s2 = {0};
    s2.id = 2;
    strcpy(s2.name, "Bilal Hossain");  //sender login
    strcpy(s2.username, "bilal"); 
    strcpy(s2.password, "bilal123");
    strcpy(s2.phone, "01710000002");
    strcpy(s2.email, "bilal@corp.com");
    strcpy(s2.department, "Marketing");
    s2.status = 1;
    strcpy(s2.createdDate, now);
    senders[senderCount++] = s2;

    User r1 = {0};
    r1.id = 1;
    strcpy(r1.name, "Chandni Akter");  //receiver login
    strcpy(r1.username, "chandni");
    strcpy(r1.password, "chandni123");
    strcpy(r1.phone, "01810000001");
    strcpy(r1.email, "chandni@corp.com");
    strcpy(r1.department, "Support");
    r1.status = 1;
    strcpy(r1.createdDate, now);
    receivers[receiverCount++] = r1;

    User r2 = {0};
    r2.id = 2;
    strcpy(r2.name, "Dipto Chowdhury"); //receiver login
    strcpy(r2.username, "dipto");
    strcpy(r2.password, "dipto123");
    strcpy(r2.phone, "01810000002");
    strcpy(r2.email, "dipto@corp.com");
    strcpy(r2.department, "Engineering");
    r2.status = 1;
    strcpy(r2.createdDate, now);
    receivers[receiverCount++] = r2;

    saveAllData();
}

/* =================================================================================
   [8] AUTH / LOGIN
   ================================================================================= */

int findUserByUsername(User *arr, int count, const char *username) {
    for (int i = 0; i < count; i++) {
        if (strcmp(arr[i].username, username) == 0) return i;
    }
    return -1;
}

int findUserById(User *arr, int count, int id) {
    for (int i = 0; i < count; i++) {
        if (arr[i].id == id) return i;
    }
    return -1;
}

int loginUser(User *arr, int count, const char *roleLabel) {
    clearScreen();
    printHeader(roleLabel);
    char username[MAX_USERNAME], password[MAX_PASSWORD];
    printf("\n  Username: ");
    readLine(username, sizeof(username));
    getPassword("  Password: ", password, sizeof(password));

    int idx = findUserByUsername(arr, count, username);
    if (idx == -1) {
        printf(CLR_RED "\n  ✖ Invalid user. No such account exists.\n" CLR_RESET);
        pressEnter();
        return -1;
    }
    if (strcmp(arr[idx].password, password) != 0) {
        printf(CLR_RED "\n  ✖ Wrong password. Please try again.\n" CLR_RESET);
        pressEnter();
        return -1;
    }
    if (!arr[idx].status) {
        printf(CLR_YELLOW "\n  ⚠ This account has been deactivated by the Admin.\n" CLR_RESET);
        pressEnter();
        return -1;
    }
    printf(CLR_BGREEN "\n  ✔ Login successful. Welcome, %s!\n" CLR_RESET, arr[idx].name);
    showProgressBar("Authenticating...", 12, 25);
    return idx;
}

int adminLogin(void) {
    clearScreen();
    printHeader("ADMIN LOGIN");
    char password[MAX_PASSWORD];
    getPassword("\n  Admin Password: ", password, sizeof(password));
    if (strcmp(sysAdmin.password, password) != 0) {
        printf(CLR_RED "\n  ✖ Wrong password.\n" CLR_RESET);
        pressEnter();
        return 0;
    }
    printf(CLR_BGREEN "\n  ✔ Admin authenticated.\n" CLR_RESET);
    showProgressBar("Authenticating...", 12, 25);
    return 1;
}

/* =================================================================================
   [9] SEARCH & SORT
   Search: linear partial (substring) search, O(n)
   Sort:   bubble sort, O(n^2) - acceptable for small in-memory directories
   ================================================================================= */

void searchUsers(User *arr, int count, UserField field, const char *query) {
    printUserTableHeader();
    int found = 0;
    for (int i = 0; i < count; i++) {
        int match = 0;
        char idbuf[16];
        switch (field) {
            case F_ID:
                sprintf(idbuf, "%d", arr[i].id);
                match = strContainsCI(idbuf, query);
                break;
            case F_NAME:     match = strContainsCI(arr[i].name, query); break;
            case F_PHONE:    match = strContainsCI(arr[i].phone, query); break;
            case F_DEPT:     match = strContainsCI(arr[i].department, query); break;
            case F_USERNAME: match = strContainsCI(arr[i].username, query); break;
            case F_STATUS:
                match = strContainsCI(arr[i].status ? "active" : "inactive", query);
                break;
        }
        if (match) { printUserRow(&arr[i]); found++; }
    }
    printUserTableFooter();
    if (!found) {
        printf(CLR_YELLOW "\n  No Results Found.\n" CLR_RESET);
    } else {
        printf(CLR_GREEN "\n  %d result(s) found.\n" CLR_RESET, found);
    }
}

void sortUsers(User *arr, int count, int mode) {
    /* mode: 1=Alphabetical(name) 2=ID 3=Department 4=Status Active-first 5=Status Inactive-first */
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            int swapNeeded = 0;
            switch (mode) {
                case 1: swapNeeded = strcasecmp(arr[j].name, arr[j + 1].name) > 0; break;
                case 2: swapNeeded = arr[j].id > arr[j + 1].id; break;
                case 3: swapNeeded = strcasecmp(arr[j].department, arr[j + 1].department) > 0; break;
                case 4: swapNeeded = arr[j].status < arr[j + 1].status; break;
                case 5: swapNeeded = arr[j].status > arr[j + 1].status; break;
            }
            if (swapNeeded) {
                User tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
            }
        }
    }
    printUserTableHeader();
    for (int i = 0; i < count; i++) printUserRow(&arr[i]);
    printUserTableFooter();
}

/* =================================================================================
   DIRECTORY (shared by Sender->Receiver Directory and Receiver->Sender Directory)
   ================================================================================= */

void showDirectory(User *arr, int count, int allowMessaging, const char *selfUsername) {
    (void)selfUsername;
    while (1) {
        clearScreen();
        printHeader(allowMessaging ? "RECEIVER DIRECTORY" : "SENDER DIRECTORY");
        printf("\n");
        if (count == 0) {
            printf(CLR_YELLOW "  No users found in this directory yet.\n" CLR_RESET);
        } else {
            printUserTableHeader();
            for (int i = 0; i < count; i++) printUserRow(&arr[i]);
            printUserTableFooter();
        }
        printf("\n  " CLR_GREEN "1." CLR_RESET " View Details\n");
        printf("  " CLR_GREEN "2." CLR_RESET " Search\n");
        printf("  " CLR_GREEN "3." CLR_RESET " Sort\n");
        printf("  " CLR_RED   "0." CLR_RESET " Back\n\n");
        int c = getIntInRange("  Select an option: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            int id = getIntInRange("  Enter ID to view: ", 0, 999999);
            int idx = findUserById(arr, count, id);
            if (idx == -1) {
                printf(CLR_RED "  Invalid user. No such ID.\n" CLR_RESET);
            } else {
                viewProfile(&arr[idx]);
            }
            pressEnter();
        } else if (c == 2) {
            printf("\n  Search by: 1.ID 2.Name 3.Phone 4.Department 5.Username 6.Status\n");
            int f = getIntInRange("  Choose field: ", 1, 6);
            char q[64];
            printf("  Enter search term: ");
            readLine(q, sizeof(q));
            printf("\n");
            searchUsers(arr, count, (UserField)(f - 1), q);
            pressEnter();
        } else if (c == 3) {
            printf("\n  Sort by: 1.Alphabetical 2.ID 3.Department 4.Online first 5.Offline first\n");
            int m = getIntInRange("  Choose: ", 1, 5);
            printf("\n");
            sortUsers(arr, count, m);
            pressEnter();
        }
    }
}

/* =================================================================================
   SHARED PROFILE VIEW
   ================================================================================= */

void viewProfile(User *u) {
    printf("\n");
    printSubHeader("USER PROFILE");
    printf(CLR_GREEN "│" CLR_RESET " ID           : %d\n", u->id);
    printf(CLR_GREEN "│" CLR_RESET " Name         : %s\n", u->name);
    printf(CLR_GREEN "│" CLR_RESET " Username     : %s\n", u->username);
    printf(CLR_GREEN "│" CLR_RESET " Phone        : %s\n", u->phone);
    printf(CLR_GREEN "│" CLR_RESET " Email        : %s\n", u->email);
    printf(CLR_GREEN "│" CLR_RESET " Department   : %s\n", u->department);
    printf(CLR_GREEN "│" CLR_RESET " Status       : %s%s%s\n", u->status ? CLR_BGREEN : CLR_RED, u->status ? "Active" : "Inactive", CLR_RESET);
    printf(CLR_GREEN "│" CLR_RESET " Created On   : %s\n", u->createdDate);
    printf(CLR_GREEN "│" CLR_RESET " Msgs Sent    : %d\n", u->messagesSent);
    printf(CLR_GREEN "│" CLR_RESET " Msgs Received: %d\n", u->messagesReceived);
    printf(CLR_GREEN "│" CLR_RESET " Avg Compress : %.2f%%\n", u->avgCompression);
}

void changePasswordUser(User *arr, int idx) {
    clearScreen();
    printHeader("CHANGE PASSWORD");
    char oldPass[MAX_PASSWORD], newPass[MAX_PASSWORD], confirmPass[MAX_PASSWORD];
    getPassword("\n  Current Password: ", oldPass, sizeof(oldPass));
    if (strcmp(arr[idx].password, oldPass) != 0) {
        printf(CLR_RED "\n  ✖ Wrong password.\n" CLR_RESET);
        pressEnter();
        return;
    }
    getPassword("  New Password: ", newPass, sizeof(newPass));
    getPassword("  Confirm New Password: ", confirmPass, sizeof(confirmPass));
    if (strlen(newPass) == 0) {
        printf(CLR_RED "\n  ✖ Password cannot be empty.\n" CLR_RESET);
    } else if (strcmp(newPass, confirmPass) != 0) {
        printf(CLR_RED "\n  ✖ Passwords do not match.\n" CLR_RESET);
    } else {
        strcpy(arr[idx].password, newPass);
        saveAllData();
        printf(CLR_BGREEN "\n  ✔ Password updated successfully.\n" CLR_RESET);
    }
    pressEnter();
}

/* =================================================================================
   [10] SENDER PORTAL
   ================================================================================= */

void senderDashboard(int selfIdx) {
    while (1) {
        User *self = &senders[selfIdx];
        clearScreen();
        printHeader("SENDER DASHBOARD");
        printf("\n  Welcome, " CLR_BGREEN "%s" CLR_RESET "  |  Department: %s  |  Msgs Sent: %d  |  Avg Compression: %.2f%%\n",
               self->name, self->department, self->messagesSent, self->avgCompression);
        printf("\n  " CLR_GREEN " 1." CLR_RESET " New Message\n");
        printf("  " CLR_GREEN " 2." CLR_RESET " Receiver Directory\n");
        printf("  " CLR_GREEN " 3." CLR_RESET " Sent History\n");
        printf("  " CLR_GREEN " 4." CLR_RESET " Compression Statistics\n");
        printf("  " CLR_GREEN " 5." CLR_RESET " My Profile\n");
        printf("  " CLR_GREEN " 6." CLR_RESET " Change Password\n");
        printf("  " CLR_GREEN " 7." CLR_RESET " Help\n");
        printf("  " CLR_GREEN " 8." CLR_RESET " About\n");
        printf("  " CLR_RED   " 0." CLR_RESET " Logout\n\n");
        int c = getIntInRange("  Select an option: ", 0, 8);
        switch (c) {
            case 1: composeMessage(selfIdx); break;
            case 2: showDirectory(receivers, receiverCount, 1, self->username); break;
            case 3: viewSentHistory(selfIdx); break;
            case 4: viewCompressionStats(selfIdx); break;
            case 5: clearScreen(); printHeader("MY PROFILE"); viewProfile(self); pressEnter(); break;
            case 6: changePasswordUser(senders, selfIdx); break;
            case 7: helpScreen(); break;
            case 8: aboutScreen(); break;
            case 0:
                printf(CLR_GREEN "\n  Logging out...\n" CLR_RESET);
                sleepMs(300);
                return;
        }
    }
}

void composeMessage(int selfIdx) {
    User *self = &senders[selfIdx];
    clearScreen();
    printHeader("NEW MESSAGE");

    if (receiverCount == 0) {
        printf(CLR_RED "\n  No receivers exist in the system yet. Contact Admin.\n" CLR_RESET);
        pressEnter();
        return;
    }

    printf("\n");
    printUserTableHeader();
    for (int i = 0; i < receiverCount; i++) printUserRow(&receivers[i]);
    printUserTableFooter();

    int rid = getIntInRange("\n  Enter Receiver ID (0 to cancel): ", 0, 999999);
    if (rid == 0) { printf(CLR_YELLOW "\n  No receiver selected. Cancelled.\n" CLR_RESET); pressEnter(); return; }
    int ridx = findUserById(receivers, receiverCount, rid);
    if (ridx == -1) {
        printf(CLR_RED "\n  Invalid receiver ID.\n" CLR_RESET);
        pressEnter();
        return;
    }
    if (!receivers[ridx].status) {
        printf(CLR_YELLOW "\n  This receiver is currently inactive.\n" CLR_RESET);
        pressEnter();
        return;
    }

    char text[MAX_MSG_LEN];
    printf("\n  Compose your message (max %d chars):\n  > ", MAX_MSG_LEN - 1);
    readLine(text, sizeof(text));

    if (strlen(text) == 0) {
        printf(CLR_RED "\n  ✖ Empty message is not allowed.\n" CLR_RESET);
        pressEnter();
        return;
    }

    if (messageCount >= MAX_MESSAGES) {
        printf(CLR_RED "\n  ✖ Message storage is full. Contact Admin.\n" CLR_RESET);
        pressEnter();
        return;
    }

    /* --- Frequency Analysis --- */
    int freq[256], unique;
    buildFrequencyTable(text, freq, &unique);

    clearScreen();
    printHeader("FREQUENCY ANALYSIS");
    printf("\n  Message length: %d characters | Unique characters: %d\n\n", (int)strlen(text), unique);
    printf(CLR_GREEN "  ┌────────────┬──────────┐\n" CLR_RESET);
    printf(CLR_GREEN "  │" CLR_RESET " %-10s " CLR_GREEN "│" CLR_RESET " %-8s " CLR_GREEN "│\n" CLR_RESET, "Character", "Freq");
    printf(CLR_GREEN "  ├────────────┼──────────┤\n" CLR_RESET);
    char lbl[16];
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            printf(CLR_GREEN "  │" CLR_RESET " %-10s " CLR_GREEN "│" CLR_RESET " %-8d " CLR_GREEN "│\n" CLR_RESET,
                   charLabel((unsigned char)i, lbl), freq[i]);
        }
    }
    printf(CLR_GREEN "  └────────────┴──────────┘\n" CLR_RESET);
    pressEnter();

    /* --- Build Huffman Tree --- */
    clearScreen();
    printHeader("GENERATING HUFFMAN TREE");
    showProgressBar("Building Min-Heap and Tree...", 16, 35);
    HuffNode *root = buildHuffmanTree(freq);

    char codes[256][MAX_CODE_LEN];
    for (int i = 0; i < 256; i++) codes[i][0] = '\0';
    char codeBuf[MAX_CODE_LEN];
    generateCodes(root, codeBuf, 0, codes);

    printf("\n");
    printSubHeader("HUFFMAN TREE");
    char prefix[512] = "";
    printHuffmanTree(root, prefix, 1, 1);
    pressEnter();

    /* --- Huffman Codes Table --- */
    clearScreen();
    printHeader("HUFFMAN CODES");
    printf("\n");
    printf(CLR_GREEN "  ┌────────────┬────────────────────────────┐\n" CLR_RESET);
    printf(CLR_GREEN "  │" CLR_RESET " %-10s " CLR_GREEN "│" CLR_RESET " %-26s " CLR_GREEN "│\n" CLR_RESET, "Character", "Huffman Code");
    printf(CLR_GREEN "  ├────────────┼────────────────────────────┤\n" CLR_RESET);
    for (int i = 0; i < 256; i++) {
        if (codes[i][0] != '\0') {
            printf(CLR_GREEN "  │" CLR_RESET " %-10s " CLR_GREEN "│" CLR_RESET " %-26s " CLR_GREEN "│\n" CLR_RESET,
                   charLabel((unsigned char)i, lbl), codes[i]);
        }
    }
    printf(CLR_GREEN "  └────────────┴────────────────────────────┘\n" CLR_RESET);
    pressEnter();

    /* --- Encode & Compression Preview --- */
    char encoded[MAX_ENCODED_LEN];
    if (!encodeText(text, codes, encoded, sizeof(encoded))) {
        printf(CLR_RED "\n  ✖ Message is too complex/large for the demo encode buffer.\n"
                        "    Please try a shorter or less varied message.\n" CLR_RESET);
        freeHuffTree(root);
        pressEnter();
        return;
    }

    int originalBits = (int)strlen(text) * 8;
    int compressedBits = (int)strlen(encoded);
    double ratio = originalBits > 0 ? (1.0 - ((double)compressedBits / (double)originalBits)) * 100.0 : 0.0;

    clearScreen();
    printHeader("COMPRESSION REPORT");
    printf("\n  Original Message   : %s\n", text);
    printf("  Encoded Message    : %.*s%s\n", 120, encoded, strlen(encoded) > 120 ? "..." : "");
    printf("  Original Bits      : %d\n", originalBits);
    printf("  Compressed Bits    : %d\n", compressedBits);
    printf("  Saved Bits         : %d\n", originalBits - compressedBits);
    printf("  Compression Ratio  : " CLR_BGREEN "%.2f%%" CLR_RESET "\n", ratio);
    printf("  Unique Characters  : %d\n", unique);
    pressEnter();

    printf("\n  " CLR_GREEN "1." CLR_RESET " Send Message   " CLR_RED "0." CLR_RESET " Cancel\n");
    int confirm = getIntInRange("  Select an option: ", 0, 1);
    if (confirm == 0) {
        printf(CLR_YELLOW "\n  Message discarded.\n" CLR_RESET);
        freeHuffTree(root);
        pressEnter();
        return;
    }

    /* --- Simulate Transfer --- */
    clearScreen();
    printHeader("SIMULATION TRANSFER");
    showTransferAnimation();

    Message m = {0};
    int maxId = 0;
    for (int i = 0; i < messageCount; i++) if (messages[i].id > maxId) maxId = messages[i].id;
    m.id = maxId + 1;
    strcpy(m.senderUsername, self->username);
    strcpy(m.receiverUsername, receivers[ridx].username);
    strncpy(m.originalText, text, MAX_MSG_LEN - 1);
    strncpy(m.encodedBits, encoded, MAX_ENCODED_LEN - 1);
    memcpy(m.codes, codes, sizeof(codes));
    memcpy(m.freq, freq, sizeof(freq));
    m.uniqueChars = unique;
    m.originalBits = originalBits;
    m.compressedBits = compressedBits;
    m.ratio = ratio;
    getCurrentTimestamp(m.timestamp, sizeof(m.timestamp));
    m.isRead = 0;

    messages[messageCount++] = m;
    self->messagesSent++;
    receivers[ridx].messagesReceived++;

    /* recompute sender's average compression */
    double total = 0; int cnt = 0;
    for (int i = 0; i < messageCount; i++) {
        if (strcmp(messages[i].senderUsername, self->username) == 0) { total += messages[i].ratio; cnt++; }
    }
    self->avgCompression = cnt ? total / cnt : 0;

    saveAllData();
    freeHuffTree(root);
    pressEnter();
}

void viewSentHistory(int selfIdx) {
    User *self = &senders[selfIdx];
    clearScreen();
    printHeader("SENT HISTORY");
    printf("\n");
    int found = 0;
    printf(CLR_GREEN "  ┌─────┬────────────────────┬──────────────┬──────────────────┬────────────┐\n" CLR_RESET);
    printf(CLR_GREEN "  │" CLR_RESET " %-3s " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-12s " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %-10s " CLR_GREEN "│\n" CLR_RESET,
           "ID", "Receiver", "Compress %", "Timestamp", "Status");
    printf(CLR_GREEN "  ├─────┼────────────────────┼──────────────┼──────────────────┼────────────┤\n" CLR_RESET);
    for (int i = 0; i < messageCount; i++) {
        if (strcmp(messages[i].senderUsername, self->username) == 0) {
            found++;
            int ridx = findUserByUsername(receivers, receiverCount, messages[i].receiverUsername);
            printf(CLR_GREEN "  │" CLR_RESET " %-3d " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-12.2f " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %-10s " CLR_GREEN "│\n" CLR_RESET,
                   messages[i].id, ridx >= 0 ? receivers[ridx].name : "Unknown", messages[i].ratio,
                   messages[i].timestamp, messages[i].isRead ? "Read" : "Unread");
        }
    }
    printf(CLR_GREEN "  └─────┴────────────────────┴──────────────┴──────────────────┴────────────┘\n" CLR_RESET);
    if (!found) printf(CLR_YELLOW "\n  No messages sent yet.\n" CLR_RESET);
    pressEnter();
}

void viewCompressionStats(int selfIdx) {
    User *self = &senders[selfIdx];
    clearScreen();
    printHeader("COMPRESSION STATISTICS");
    double total = 0, best = -1, worst = 101;
    int cnt = 0;
    for (int i = 0; i < messageCount; i++) {
        if (strcmp(messages[i].senderUsername, self->username) == 0) {
            total += messages[i].ratio;
            if (messages[i].ratio > best) best = messages[i].ratio;
            if (messages[i].ratio < worst) worst = messages[i].ratio;
            cnt++;
        }
    }
    printf("\n");
    if (cnt == 0) {
        printf(CLR_YELLOW "  No messages sent yet, no statistics available.\n" CLR_RESET);
    } else {
        printf("  Total Messages Sent   : %d\n", cnt);
        printf("  Average Compression   : %.2f%%\n", total / cnt);
        printf("  Best Compression      : %.2f%%\n", best);
        printf("  Worst Compression     : %.2f%%\n", worst);
    }
    pressEnter();
}

/* =================================================================================
   [11] RECEIVER PORTAL
   ================================================================================= */

void receiverDashboard(int selfIdx) {
    while (1) {
        User *self = &receivers[selfIdx];
        int unread = 0;
        for (int i = 0; i < messageCount; i++)
            if (strcmp(messages[i].receiverUsername, self->username) == 0 && !messages[i].isRead) unread++;

        clearScreen();
        printHeader("RECEIVER DASHBOARD");
        printf("\n  Welcome, " CLR_BGREEN "%s" CLR_RESET "  |  Department: %s  |  Unread Messages: %s%d%s\n",
               self->name, self->department, unread ? CLR_YELLOW : CLR_GREEN, unread, CLR_RESET);
        printf("\n  " CLR_GREEN " 1." CLR_RESET " Inbox\n");
        printf("  " CLR_GREEN " 2." CLR_RESET " Sender Directory\n");
        printf("  " CLR_GREEN " 3." CLR_RESET " Received History\n");
        printf("  " CLR_GREEN " 4." CLR_RESET " My Profile\n");
        printf("  " CLR_GREEN " 5." CLR_RESET " Change Password\n");
        printf("  " CLR_GREEN " 6." CLR_RESET " Help\n");
        printf("  " CLR_GREEN " 7." CLR_RESET " About\n");
        printf("  " CLR_RED   " 0." CLR_RESET " Logout\n\n");
        int c = getIntInRange("  Select an option: ", 0, 7);
        switch (c) {
            case 1: viewInbox(selfIdx); break;
            case 2: showDirectory(senders, senderCount, 0, self->username); break;
            case 3: viewReceivedHistory(selfIdx); break;
            case 4: clearScreen(); printHeader("MY PROFILE"); viewProfile(self); pressEnter(); break;
            case 5: changePasswordUser(receivers, selfIdx); break;
            case 6: helpScreen(); break;
            case 7: aboutScreen(); break;
            case 0:
                printf(CLR_GREEN "\n  Logging out...\n" CLR_RESET);
                sleepMs(300);
                return;
        }
    }
}

void viewInbox(int selfIdx) {
    User *self = &receivers[selfIdx];
    while (1) {
        clearScreen();
        printHeader("INBOX");
        printf("\n");
        int found = 0;
        printf(CLR_GREEN "  ┌─────┬────────────────────┬──────────────────┬────────────┐\n" CLR_RESET);
        printf(CLR_GREEN "  │" CLR_RESET " %-3s " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %-10s " CLR_GREEN "│\n" CLR_RESET,
               "ID", "Sender", "Timestamp", "Status");
        printf(CLR_GREEN "  ├─────┼────────────────────┼──────────────────┼────────────┤\n" CLR_RESET);
        for (int i = 0; i < messageCount; i++) {
            if (strcmp(messages[i].receiverUsername, self->username) == 0) {
                found++;
                int sidx = findUserByUsername(senders, senderCount, messages[i].senderUsername);
                printf(CLR_GREEN "  │" CLR_RESET " %-3d " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %s%-10s%s " CLR_GREEN "│\n" CLR_RESET,
                       messages[i].id, sidx >= 0 ? senders[sidx].name : "Unknown", messages[i].timestamp,
                       messages[i].isRead ? CLR_DIM : CLR_YELLOW, messages[i].isRead ? "Read" : "Unread", CLR_RESET);
            }
        }
        printf(CLR_GREEN "  └─────┴────────────────────┴──────────────────┴────────────┘\n" CLR_RESET);
        if (!found) printf(CLR_YELLOW "\n  Your inbox is empty.\n" CLR_RESET);

        printf("\n  " CLR_GREEN "1." CLR_RESET " Open a Message   " CLR_RED "0." CLR_RESET " Back\n\n");
        int c = getIntInRange("  Select an option: ", 0, 1);
        if (c == 0) return;
        openMessageFlow(selfIdx);
    }
}

void openMessageFlow(int selfIdx) {
    User *self = &receivers[selfIdx];
    int mid = getIntInRange("\n  Enter Message ID to open: ", 0, 999999);
    int midx = -1;
    for (int i = 0; i < messageCount; i++) if (messages[i].id == mid) { midx = i; break; }

    if (midx == -1) {
        printf(CLR_RED "\n  Invalid message ID.\n" CLR_RESET);
        pressEnter();
        return;
    }

    /* SECURITY: message ownership check */
    if (strcmp(messages[midx].receiverUsername, self->username) != 0) {
        clearScreen();
        printHeader("ACCESS DENIED");
        printf(CLR_RED "\n  **************\n");
        printf("  Access Denied\n");
        printf("  This message belongs to another receiver.\n");
        printf("  **************\n" CLR_RESET);
        pressEnter();
        return;
    }

    Message *m = &messages[midx];
    int sidx = findUserByUsername(senders, senderCount, m->senderUsername);

    clearScreen();
    printHeader("MESSAGE VIEWER");
    printf("\n  From      : %s\n", sidx >= 0 ? senders[sidx].name : m->senderUsername);
    printf("  Received  : %s\n", m->timestamp);
    printf("\n  " CLR_GREEN "1." CLR_RESET " View Encoded Message\n");
    printf("  " CLR_GREEN "2." CLR_RESET " View Huffman Tree\n");
    printf("  " CLR_GREEN "3." CLR_RESET " Decode Message\n");
    printf("  " CLR_GREEN "4." CLR_RESET " Compression Report\n");
    printf("  " CLR_RED   "0." CLR_RESET " Back\n\n");
    int c = getIntInRange("  Select an option: ", 0, 4);

    switch (c) {
        case 1:
            printf("\n  Encoded Bit Stream:\n  %s\n", m->encodedBits);
            pressEnter();
            break;
        case 2: {
            HuffNode *root = buildDecodeTreeFromCodes(m->codes);
            printf("\n");
            printSubHeader("HUFFMAN TREE (rebuilt from transmitted code table)");
            char prefix[512] = "";
            printHuffmanTree(root, prefix, 1, 1);
            freeHuffTree(root);
            pressEnter();
            break;
        }
        case 3: {
            HuffNode *root = buildDecodeTreeFromCodes(m->codes);
            char decoded[MAX_MSG_LEN];
            showProgressBar("Decoding message...", 14, 30);
            int ok = decodeText(root, m->encodedBits, (int)strlen(m->originalText), decoded, sizeof(decoded));
            if (ok) {
                printf(CLR_BGREEN "\n  ✔ Decoded Message: " CLR_RESET "%s\n", decoded);
                m->isRead = 1;
                saveAllData();
            } else {
                printf(CLR_RED "\n  ✖ Decoding failed. The data stream appears corrupted.\n" CLR_RESET);
            }
            freeHuffTree(root);
            pressEnter();
            break;
        }
        case 4:
            printf("\n  Original Message   : %s\n", m->originalText);
            printf("  Original Bits      : %d\n", m->originalBits);
            printf("  Compressed Bits    : %d\n", m->compressedBits);
            printf("  Saved Bits         : %d\n", m->originalBits - m->compressedBits);
            printf("  Compression Ratio  : " CLR_BGREEN "%.2f%%" CLR_RESET "\n", m->ratio);
            printf("  Unique Characters  : %d\n", m->uniqueChars);
            pressEnter();
            break;
        default: break;
    }
}

void viewReceivedHistory(int selfIdx) {
    User *self = &receivers[selfIdx];
    clearScreen();
    printHeader("RECEIVED HISTORY");
    printf("\n");
    int found = 0;
    printf(CLR_GREEN "  ┌─────┬────────────────────┬──────────────┬──────────────────┬────────────┐\n" CLR_RESET);
    printf(CLR_GREEN "  │" CLR_RESET " %-3s " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-12s " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %-10s " CLR_GREEN "│\n" CLR_RESET,
           "ID", "Sender", "Compress %", "Timestamp", "Status");
    printf(CLR_GREEN "  ├─────┼────────────────────┼──────────────┼──────────────────┼────────────┤\n" CLR_RESET);
    for (int i = 0; i < messageCount; i++) {
        if (strcmp(messages[i].receiverUsername, self->username) == 0) {
            found++;
            int sidx = findUserByUsername(senders, senderCount, messages[i].senderUsername);
            printf(CLR_GREEN "  │" CLR_RESET " %-3d " CLR_GREEN "│" CLR_RESET " %-18s " CLR_GREEN "│" CLR_RESET " %-12.2f " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│" CLR_RESET " %-10s " CLR_GREEN "│\n" CLR_RESET,
                   messages[i].id, sidx >= 0 ? senders[sidx].name : "Unknown", messages[i].ratio,
                   messages[i].timestamp, messages[i].isRead ? "Read" : "Unread");
        }
    }
    printf(CLR_GREEN "  └─────┴────────────────────┴──────────────┴──────────────────┴────────────┘\n" CLR_RESET);
    if (!found) printf(CLR_YELLOW "\n  No messages received yet.\n" CLR_RESET);
    pressEnter();
}

/* =================================================================================
   [12] ADMIN PORTAL
   ================================================================================= */

void adminDashboard(void) {
    while (1) {
        clearScreen();
        printHeader("ADMIN DASHBOARD");
        printf("\n  Senders: %d   Receivers: %d   Messages: %d\n", senderCount, receiverCount, messageCount);
        printf("\n  " CLR_GREEN " 1." CLR_RESET " Manage Senders\n");
        printf("  " CLR_GREEN " 2." CLR_RESET " Manage Receivers\n");
        printf("  " CLR_GREEN " 3." CLR_RESET " System Statistics\n");
        printf("  " CLR_GREEN " 4." CLR_RESET " Message Logs\n");
        printf("  " CLR_GREEN " 5." CLR_RESET " Backup Data\n");
        printf("  " CLR_GREEN " 6." CLR_RESET " Restore Data\n");
        printf("  " CLR_GREEN " 7." CLR_RESET " Export Report\n");
        printf("  " CLR_GREEN " 8." CLR_RESET " Future Online Implementation\n");
        printf("  " CLR_GREEN " 9." CLR_RESET " Help\n");
        printf("  " CLR_GREEN "10." CLR_RESET " About\n");
        printf("  " CLR_RED   " 0." CLR_RESET " Logout\n\n");
        int c = getIntInRange("  Select an option: ", 0, 10);
        switch (c) {
            case 1: manageUsers(senders, &senderCount, "SENDER"); break;
            case 2: manageUsers(receivers, &receiverCount, "RECEIVER"); break;
            case 3: systemStatistics(); break;
            case 4: messageLogs(); break;
            case 5: backupData(); break;
            case 6: restoreData(); break;
            case 7: exportReport(); break;
            case 8: futureOnlineImplementation(); break;
            case 9: helpScreen(); break;
            case 10: aboutScreen(); break;
            case 0:
                printf(CLR_GREEN "\n  Logging out...\n" CLR_RESET);
                sleepMs(300);
                return;
        }
    }
}

void manageUsers(User *arr, int *count, const char *roleName) {
    while (1) {
        clearScreen();
        char title[64];
        snprintf(title, sizeof(title), "MANAGE %sS", roleName);
        printHeader(title);
        printf("\n");
        if (*count == 0) {
            printf(CLR_YELLOW "  No %s accounts yet.\n" CLR_RESET, roleName);
        } else {
            printUserTableHeader();
            for (int i = 0; i < *count; i++) printUserRow(&arr[i]);
            printUserTableFooter();
        }
        printf("\n  " CLR_GREEN "1." CLR_RESET " Create User\n");
        printf("  " CLR_GREEN "2." CLR_RESET " Edit User\n");
        printf("  " CLR_GREEN "3." CLR_RESET " Delete User\n");
        printf("  " CLR_GREEN "4." CLR_RESET " Search User\n");
        printf("  " CLR_GREEN "5." CLR_RESET " Sort Users\n");
        printf("  " CLR_GREEN "6." CLR_RESET " Activate / Deactivate User\n");
        printf("  " CLR_GREEN "7." CLR_RESET " Reset Password\n");
        printf("  " CLR_RED   "0." CLR_RESET " Back\n\n");
        int c = getIntInRange("  Select an option: ", 0, 7);
        switch (c) {
            case 1: createUserFlow(arr, count, roleName); break;
            case 2: editUserFlow(arr, *count); break;
            case 3: deleteUserFlow(arr, count); break;
            case 4: {
                printf("\n  Search by: 1.ID 2.Name 3.Phone 4.Department 5.Username 6.Status\n");
                int f = getIntInRange("  Choose field: ", 1, 6);
                char q[64];
                printf("  Enter search term: ");
                readLine(q, sizeof(q));
                printf("\n");
                searchUsers(arr, *count, (UserField)(f - 1), q);
                pressEnter();
                break;
            }
            case 5: {
                printf("\n  Sort by: 1.Alphabetical 2.ID 3.Department 4.Online first 5.Offline first\n");
                int m = getIntInRange("  Choose: ", 1, 5);
                printf("\n");
                sortUsers(arr, *count, m);
                pressEnter();
                break;
            }
            case 6: toggleStatusFlow(arr, *count); break;
            case 7: resetPasswordFlow(arr, *count); break;
            case 0: return;
        }
    }
}

void createUserFlow(User *arr, int *count, const char *roleName) {
    clearScreen();
    printHeader("CREATE USER");
    if (*count >= MAX_USERS) {
        printf(CLR_RED "\n  User storage full.\n" CLR_RESET);
        pressEnter();
        return;
    }
    User u = {0};
    printf("\n  Full Name       : "); readLine(u.name, sizeof(u.name));
    printf("  Username        : "); readLine(u.username, sizeof(u.username));

    if (findUserByUsername(arr, *count, u.username) != -1) {
        printf(CLR_RED "\n  ✖ Duplicate username. This user already exists.\n" CLR_RESET);
        pressEnter();
        return;
    }
    if (strlen(u.username) == 0 || strlen(u.name) == 0) {
        printf(CLR_RED "\n  ✖ Name and Username cannot be empty.\n" CLR_RESET);
        pressEnter();
        return;
    }

    getPassword("  Password        : ", u.password, sizeof(u.password));
    printf("  Phone           : "); readLine(u.phone, sizeof(u.phone));
    printf("  Email           : "); readLine(u.email, sizeof(u.email));
    printf("  Department      : "); readLine(u.department, sizeof(u.department));

    int maxId = 0;
    for (int i = 0; i < *count; i++) if (arr[i].id > maxId) maxId = arr[i].id;
    u.id = maxId + 1;
    u.status = 1;
    getCurrentTimestamp(u.createdDate, sizeof(u.createdDate));
    u.messagesSent = 0;
    u.messagesReceived = 0;
    u.avgCompression = 0;

    arr[(*count)++] = u;
    saveAllData();
    printf(CLR_BGREEN "\n  ✔ %s account created successfully. (ID: %d)\n" CLR_RESET, roleName, u.id);
    pressEnter();
}

void editUserFlow(User *arr, int count) {
    int id = getIntInRange("\n  Enter ID to edit (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    int idx = findUserById(arr, count, id);
    if (idx == -1) {
        printf(CLR_RED "\n  Invalid user.\n" CLR_RESET);
        pressEnter();
        return;
    }
    User *u = &arr[idx];
    char buf[MAX_EMAIL];
    printf("\n  Leave field blank to keep current value.\n");
    printf("  Name [%s]: ", u->name); readLine(buf, sizeof(buf)); if (strlen(buf)) strncpy(u->name, buf, MAX_NAME - 1);
    printf("  Phone [%s]: ", u->phone); readLine(buf, sizeof(buf)); if (strlen(buf)) strncpy(u->phone, buf, MAX_PHONE - 1);
    printf("  Email [%s]: ", u->email); readLine(buf, sizeof(buf)); if (strlen(buf)) strncpy(u->email, buf, MAX_EMAIL - 1);
    printf("  Department [%s]: ", u->department); readLine(buf, sizeof(buf)); if (strlen(buf)) strncpy(u->department, buf, MAX_DEPT - 1);
    saveAllData();
    printf(CLR_BGREEN "\n  ✔ User updated successfully.\n" CLR_RESET);
    pressEnter();
}

void deleteUserFlow(User *arr, int *count) {
    int id = getIntInRange("\n  Enter ID to delete (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    int idx = findUserById(arr, *count, id);
    if (idx == -1) {
        printf(CLR_RED "\n  Invalid user.\n" CLR_RESET);
        pressEnter();
        return;
    }
    printf(CLR_YELLOW "  Confirm delete user '%s'? (1=Yes 0=No): " CLR_RESET, arr[idx].name);
    int confirm = getIntInRange("", 0, 1);
    if (!confirm) return;
    for (int i = idx; i < *count - 1; i++) arr[i] = arr[i + 1];
    (*count)--;
    saveAllData();
    printf(CLR_BGREEN "\n  ✔ User deleted.\n" CLR_RESET);
    pressEnter();
}

void resetPasswordFlow(User *arr, int count) {
    int id = getIntInRange("\n  Enter ID to reset password (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    int idx = findUserById(arr, count, id);
    if (idx == -1) {
        printf(CLR_RED "\n  Invalid user.\n" CLR_RESET);
        pressEnter();
        return;
    }
    char newPass[MAX_PASSWORD];
    getPassword("  New Password: ", newPass, sizeof(newPass));
    strcpy(arr[idx].password, newPass);
    saveAllData();
    printf(CLR_BGREEN "\n  ✔ Password reset for '%s'.\n" CLR_RESET, arr[idx].name);
    pressEnter();
}

void toggleStatusFlow(User *arr, int count) {
    int id = getIntInRange("\n  Enter ID to activate/deactivate (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    int idx = findUserById(arr, count, id);
    if (idx == -1) {
        printf(CLR_RED "\n  Invalid user.\n" CLR_RESET);
        pressEnter();
        return;
    }
    arr[idx].status = !arr[idx].status;
    saveAllData();
    printf(CLR_BGREEN "\n  ✔ '%s' is now %s.\n" CLR_RESET, arr[idx].name, arr[idx].status ? "Active" : "Inactive");
    pressEnter();
}

void systemStatistics(void) {
    clearScreen();
    printHeader("SYSTEM STATISTICS");
    int activeSenders = 0, activeReceivers = 0;
    for (int i = 0; i < senderCount; i++) if (senders[i].status) activeSenders++;
    for (int i = 0; i < receiverCount; i++) if (receivers[i].status) activeReceivers++;

    double totalRatio = 0;
    for (int i = 0; i < messageCount; i++) totalRatio += messages[i].ratio;

    printf("\n  Total Senders          : %d (Active: %d, Inactive: %d)\n", senderCount, activeSenders, senderCount - activeSenders);
    printf("  Total Receivers        : %d (Active: %d, Inactive: %d)\n", receiverCount, activeReceivers, receiverCount - activeReceivers);
    printf("  Total Messages Sent    : %d\n", messageCount);
    printf("  Average Compression    : %.2f%%\n", messageCount ? totalRatio / messageCount : 0.0);
    pressEnter();
}

void messageLogs(void) {
    clearScreen();
    printHeader("MESSAGE LOGS");
    printf("\n");
    printf(CLR_GREEN "  ┌─────┬────────────────┬────────────────┬──────────────┬──────────────────┐\n" CLR_RESET);
    printf(CLR_GREEN "  │" CLR_RESET " %-3s " CLR_GREEN "│" CLR_RESET " %-14s " CLR_GREEN "│" CLR_RESET " %-14s " CLR_GREEN "│" CLR_RESET " %-12s " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│\n" CLR_RESET,
           "ID", "Sender", "Receiver", "Compress %", "Timestamp");
    printf(CLR_GREEN "  ├─────┼────────────────┼────────────────┼──────────────┼──────────────────┤\n" CLR_RESET);
    for (int i = 0; i < messageCount; i++) {
        printf(CLR_GREEN "  │" CLR_RESET " %-3d " CLR_GREEN "│" CLR_RESET " %-14s " CLR_GREEN "│" CLR_RESET " %-14s " CLR_GREEN "│" CLR_RESET " %-12.2f " CLR_GREEN "│" CLR_RESET " %-17s " CLR_GREEN "│\n" CLR_RESET,
               messages[i].id, messages[i].senderUsername, messages[i].receiverUsername, messages[i].ratio, messages[i].timestamp);
    }
    printf(CLR_GREEN "  └─────┴────────────────┴────────────────┴──────────────┴──────────────────┘\n" CLR_RESET);
    if (messageCount == 0) printf(CLR_YELLOW "\n  No message history yet.\n" CLR_RESET);
    pressEnter();
}

void backupData(void) {
    clearScreen();
    printHeader("BACKUP DATA");
    createDirIfMissing(BACKUP_DIR);
    saveAllData();

    const char *pairs[6][2] = {
        {FILE_ADMIN, BACKUP_DIR "/admin.bak"},
        {FILE_SENDERS, BACKUP_DIR "/senders.bak"},
        {FILE_RECEIVERS, BACKUP_DIR "/receivers.bak"},
        {FILE_MESSAGES, BACKUP_DIR "/messages.bak"},
        {FILE_HISTORY, BACKUP_DIR "/history.bak"},
        {FILE_SETTINGS, BACKUP_DIR "/settings.bak"}
    };
    showProgressBar("Creating backup snapshot...", 14, 30);
    int ok = 1;
    for (int i = 0; i < 6; i++) {
        FILE *src = fopen(pairs[i][0], "rb");
        if (!src) continue;
        FILE *dst = fopen(pairs[i][1], "wb");
        if (!dst) { fclose(src); ok = 0; continue; }
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), src)) > 0) fwrite(buf, 1, n, dst);
        fclose(src);
        fclose(dst);
    }
    if (ok) printf(CLR_BGREEN "\n  ✔ Backup completed successfully into '%s/'.\n" CLR_RESET, BACKUP_DIR);
    else printf(CLR_YELLOW "\n  ⚠ Backup completed with some warnings.\n" CLR_RESET);
    pressEnter();
}

void restoreData(void) {
    clearScreen();
    printHeader("RESTORE DATA");
    printf(CLR_YELLOW "\n  This will overwrite current data with the last backup. Continue? (1=Yes 0=No): " CLR_RESET);
    int confirm = getIntInRange("", 0, 1);
    if (!confirm) return;

    const char *pairs[6][2] = {
        {BACKUP_DIR "/admin.bak", FILE_ADMIN},
        {BACKUP_DIR "/senders.bak", FILE_SENDERS},
        {BACKUP_DIR "/receivers.bak", FILE_RECEIVERS},
        {BACKUP_DIR "/messages.bak", FILE_MESSAGES},
        {BACKUP_DIR "/history.bak", FILE_HISTORY},
        {BACKUP_DIR "/settings.bak", FILE_SETTINGS}
    };
    showProgressBar("Restoring from backup...", 14, 30);
    int any = 0;
    for (int i = 0; i < 6; i++) {
        FILE *src = fopen(pairs[i][0], "rb");
        if (!src) continue;
        any = 1;
        FILE *dst = fopen(pairs[i][1], "wb");
        if (!dst) { fclose(src); continue; }
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), src)) > 0) fwrite(buf, 1, n, dst);
        fclose(src);
        fclose(dst);
    }
    if (!any) {
        printf(CLR_RED "\n  ✖ No backup found. Please run Backup Data first.\n" CLR_RESET);
    } else {
        loadAllData();
        printf(CLR_BGREEN "\n  ✔ Data restored successfully.\n" CLR_RESET);
    }
    pressEnter();
}

void exportReport(void) {
    clearScreen();
    printHeader("EXPORT REPORT");
    FILE *fp = fopen("report.txt", "w");
    if (!fp) {
        printf(CLR_RED "\n  ✖ Could not create report.txt\n" CLR_RESET);
        pressEnter();
        return;
    }
    char now[MAX_DATE];
    getCurrentTimestamp(now, sizeof(now));
    double totalRatio = 0;
    for (int i = 0; i < messageCount; i++) totalRatio += messages[i].ratio;

    fprintf(fp, "================================================\n");
    fprintf(fp, " %s - SYSTEM REPORT\n", APP_NAME);
    fprintf(fp, " Generated: %s\n", now);
    fprintf(fp, "================================================\n\n");
    fprintf(fp, "Total Senders     : %d\n", senderCount);
    fprintf(fp, "Total Receivers   : %d\n", receiverCount);
    fprintf(fp, "Total Messages    : %d\n", messageCount);
    fprintf(fp, "Avg Compression   : %.2f%%\n\n", messageCount ? totalRatio / messageCount : 0.0);

    fprintf(fp, "-- Message Log --\n");
    for (int i = 0; i < messageCount; i++) {
        fprintf(fp, "[%d] %s -> %s | %.2f%% | %s\n",
                messages[i].id, messages[i].senderUsername, messages[i].receiverUsername,
                messages[i].ratio, messages[i].timestamp);
    }
    fclose(fp);
    showProgressBar("Exporting report...", 10, 30);
    printf(CLR_BGREEN "\n  ✔ Report exported to 'report.txt'.\n" CLR_RESET);
    pressEnter();
}

/* =================================================================================
   [14] FUTURE ONLINE IMPLEMENTATION MODULE (educational only — no networking code)
   ================================================================================= */

void futureOnlineImplementation(void) {
    clearScreen();
    printHeader("FUTURE ONLINE IMPLEMENTATION");
    printf(CLR_YELLOW "\n  Current Version : " CLR_RESET "Offline Simulation (in-memory + file based)\n");
    printf(CLR_BGREEN   "  Future Version  : " CLR_RESET "Real Internet Communication\n\n");

    printSubHeader("PLANNED DATA FLOW");
    printf(CLR_GREEN "\n  Sender\n    │\n    ▼\n  Compression (Huffman)\n    │\n    ▼\n  Encryption (AES)\n    │\n    ▼\n"
           "  Internet\n    │\n    ▼\n  Cloud Server\n    │\n    ▼\n  Receiver\n    │\n    ▼\n  Decryption (AES)\n    │\n    ▼\n"
           "  Decompression (Huffman)\n" CLR_RESET);

    printSubHeader("TECHNOLOGIES TO INTEGRATE");
    printf("\n  " CLR_GREEN "• TCP Socket Programming " CLR_RESET "- reliable client/server byte streams\n");
    printf("  " CLR_GREEN "• WebSocket             " CLR_RESET "- real-time bidirectional messaging\n");
    printf("  " CLR_GREEN "• Cloud Server          " CLR_RESET "- hosts the message broker & user database\n");
    printf("  " CLR_GREEN "• AES Encryption        " CLR_RESET "- secures the compressed payload in transit\n");
    printf("  " CLR_GREEN "• User Authentication   " CLR_RESET "- tokens/sessions replacing local file logins\n");
    printf("  " CLR_GREEN "• Database              " CLR_RESET "- persistent, multi-client user & message storage\n");
    printf("  " CLR_GREEN "• Message Queue         " CLR_RESET "- reliable delivery & offline receiver buffering\n");
    printf(CLR_DIM "\n  Note: This module is descriptive only. No networking code is implemented\n"
           "  in this offline simulator, by design.\n" CLR_RESET);
    pressEnter();
}

/* =================================================================================
   [15] HELP / ABOUT
   ================================================================================= */

void helpScreen(void) {
    clearScreen();
    printHeader("HELP - HOW HUFFMAN CODING WORKS");
    printf("\n  1. " CLR_GREEN "Frequency Analysis" CLR_RESET " - Count how often each character appears. O(n)\n");
    printf("  2. " CLR_GREEN "Build Min-Heap" CLR_RESET "     - Insert every character as a leaf node. O(k log k)\n");
    printf("  3. " CLR_GREEN "Build Tree" CLR_RESET "         - Repeatedly merge the two lowest-frequency\n"
           "                       nodes until one root remains (greedy).\n");
    printf("  4. " CLR_GREEN "Generate Codes" CLR_RESET "     - Traverse the tree; left=0, right=1. Frequent\n"
           "                       characters end up with shorter codes.\n");
    printf("  5. " CLR_GREEN "Encode" CLR_RESET "             - Replace each character with its code. O(n)\n");
    printf("  6. " CLR_GREEN "Decode" CLR_RESET "             - Walk the tree bit by bit, emitting a character\n"
           "                       each time a leaf is reached. O(m)\n");
    printSubHeader("TIME COMPLEXITY SUMMARY");
    printf("\n  Frequency Table Build : O(n)\n");
    printf("  Min-Heap Build         : O(k log k)\n");
    printf("  Huffman Tree Build     : O(k log k)\n");
    printf("  Code Generation        : O(k)\n");
    printf("  Encoding               : O(n)\n");
    printf("  Decoding               : O(m)\n");
    printf("  Linear Search          : O(n)\n");
    printf("  Bubble Sort            : O(n^2)\n");
    printf(CLR_DIM "\n  n = message length, k = unique characters, m = encoded bit length\n" CLR_RESET);
    pressEnter();
}

void aboutScreen(void) {
    clearScreen();
    printHeader("ABOUT");
    printf("\n  Project    : %s\n", APP_NAME);
    printf("  Subtitle   : %s\n", APP_SUBTITLE);
    printf("  Version    : %s\n", APP_VERSION);
    printf("  Algorithm  : Huffman Coding (Greedy Algorithm)\n");
    printf("  Language   : ANSI C (C17 Compatible)\n");
    printf("  Course     : %s\n", APP_COURSE);
    printf("  Developer  : %s\n", APP_DEVELOPER);
    printf("  Department : %s\n", APP_DEPARTMENT);
    pressEnter();
}

/* =================================================================================
   [16] MAIN ENTRY POINT
   ================================================================================= */

int main(void) {
    enableAnsi();
    srand((unsigned int)time(NULL));

    int corrupted = loadAllData();
    showSplash();
    if (corrupted) {
        printf(CLR_YELLOW "\n  ⚠ Warning: one or more data files appeared corrupted and were reset.\n" CLR_RESET);
        pressEnter();
    }

    while (1) {
        clearScreen();
        printHeader("CHOOSE PORTAL");
        printf("\n  " CLR_GREEN "1." CLR_RESET " Sender Login\n");
        printf("  " CLR_GREEN "2." CLR_RESET " Receiver Login\n");
        printf("  " CLR_GREEN "3." CLR_RESET " Admin Login\n");
        printf("  " CLR_RED   "0." CLR_RESET " Exit\n\n");
        int choice = getIntInRange("  Select an option: ", 0, 3);

        if (choice == 1) {
            int idx = loginUser(senders, senderCount, "SENDER LOGIN");
            if (idx != -1) senderDashboard(idx);
        } else if (choice == 2) {
            int idx = loginUser(receivers, receiverCount, "RECEIVER LOGIN");
            if (idx != -1) receiverDashboard(idx);
        } else if (choice == 3) {
            if (adminLogin()) adminDashboard();
        } else if (choice == 0) {
            saveAllData();
            clearScreen();
            printHeader("GOODBYE");
            typeText("\n  Thank you for using Hide Your Message Pro.", 15);
            printf("\n");
            break;
        }
    }
    return 0;
}