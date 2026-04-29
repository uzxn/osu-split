#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VERSION "v0.2.1"

#define STR_SIZE (1 << 12)   // 4096
#define COUNT_MAX (1 << 19)  // 524288
#define SPACES "        "    // 8 spaces

#define GET_BIT(x, n) ((x >> n) & 1)
#define str_equal(s1, s2) (strcmp(s1, s2) == 0)
#define str_equal_n(s1, s2) (strncmp(s1, s2, strlen(s2)) == 0)
#define error_exit(...)                      \
  do {                                       \
    fprintf(stderr, "[ERROR] " __VA_ARGS__); \
    exit(-1);                                \
  } while (0);

typedef char string[STR_SIZE];

FILE* in;
int total, totalLN, n_intv;
bool afterHitObjects, selected[COUNT_MAX];
string str;

struct object {
  int head, tail;
} obj[COUNT_MAX];

struct segment {
  int head, tail, count, countLN;
} merged[COUNT_MAX];

struct interval {
  int order, head, length, total_before, totalLN_before;
} intv[COUNT_MAX];

char* padDigit(int num) {
  int digit = 0;
  for (; num; num /= 10) digit++;
  if (digit > 8) return NULL;
  return SPACES + 8 - digit;
}

int min(int a, int b) { return a < b ? a : b; }
int max(int a, int b) { return a > b ? a : b; }

int cmp_object_by_head_and_tail_min(const void* aa, const void* bb) {
  struct object *a = (struct object*)aa, *b = (struct object*)bb;
  if (a->head < b->head) return -1;
  if (a->head > b->head) return 1;
  if (a->tail < b->tail) return -1;
  if (a->tail > b->tail) return 1;
  return 0;
}

int cmp_interval_by_order_min(const void* aa, const void* bb) {
  struct interval *a = (struct interval*)aa, *b = (struct interval*)bb;
  if (a->order < b->order) return -1;
  if (a->order > b->order) return 1;
  return 0;
}

int cmp_interval_by_length_max(const void* aa, const void* bb) {
  struct interval *a = (struct interval*)aa, *b = (struct interval*)bb;
  if (a->length < b->length) return 1;
  if (a->length > b->length) return -1;
  return 0;
}

void get_selected(char* str, bool* selected) {
  int n = 0;
  for (size_t i = 0; str[i]; i++) {
    if (isdigit(str[i])) {
      n = n * 10 + str[i] - '0';
    } else {
      selected[n] = 1;
      n = 0;
    }
  }
  selected[n] = 1;
}

void findInterval(struct object* obj, int n_obj, struct interval* intv,
                  int* n_intv) {
  if (n_obj < 1) return;
  qsort(obj, n_obj, sizeof(struct object), cmp_object_by_head_and_tail_min);

  memset(merged, 0, sizeof(merged));
  merged[0].head = obj[0].head;
  merged[0].tail = obj[0].tail;
  merged[0].count = 1;
  merged[0].countLN = (obj[0].head != obj[0].tail);

  int n_merged = 1;
  for (int i = 1; i < n_obj; i++) {
    if (merged[n_merged - 1].tail >= obj[i].head) {
      merged[n_merged - 1].tail = max(merged[n_merged - 1].tail, obj[i].tail);
      merged[n_merged - 1].count++;
      merged[n_merged - 1].countLN += (obj[i].head != obj[i].tail);
    } else {
      n_merged++;
      merged[n_merged - 1].head = obj[i].head;
      merged[n_merged - 1].tail = obj[i].tail;
      merged[n_merged - 1].count = 1;
      merged[n_merged - 1].countLN = (obj[i].head != obj[i].tail);
    }
  }

  *n_intv = 0;
  for (int i = 1, t = 0, tLN = 0; i < n_merged; i++) {
    t += merged[i - 1].count;
    tLN += merged[i - 1].countLN;
    if (merged[i].head - merged[i - 1].tail < 1000) continue;
    intv[*n_intv].order = *n_intv + 1;
    intv[*n_intv].total_before = t;
    intv[*n_intv].totalLN_before = tLN;
    intv[*n_intv].head = merged[i - 1].tail;
    intv[*n_intv].length = merged[i].head - merged[i - 1].tail;
    (*n_intv)++;
  }
}

int main(int argc, char** argv) {
  if (argc == 1) {
    printf("osu-split %s - osu!mania Beatmap Break Analyzer\n", VERSION);
    printf("Usage: %s <beatmap.osu> [N/-x,y,z,...] [-ln]\n", argv[0]);
    return 0;
  }

  in = fopen(argv[1], "r");
  if (in == NULL) error_exit("File not found: %s\n", argv[1]);

  total = totalLN = n_intv = 0;
  afterHitObjects = 0;
  memset(str, 0, sizeof(str));
  memset(obj, 0, sizeof(obj));
  memset(intv, 0, sizeof(intv));

  for (int cur = 0; fgets(str, STR_SIZE, in) != NULL;) {
    if (str_equal(str, "\n")) continue;  // 空字符串
    if (str_equal(str, "[HitObjects]\n")) {
      afterHitObjects = 1;
      continue;
    }
    if (afterHitObjects) {
      total++;
      int head = 0, tail = 0, type = 0;
      sscanf(str, "%*d,%*d,%d,%d,%*d,%d", &head, &type, &tail);
      if (GET_BIT(type, 7) == 1) {
        totalLN++;
      } else {
        tail = head;
      }
      obj[cur].head = head;
      obj[cur].tail = tail;
      cur++;
    }
  }
  fclose(in);
  findInterval(obj, total, intv, &n_intv);

  if (argc == 2) {
    printf("Total: %d\n", total);
    printf("LongN: %d\n", totalLN);
    printf("Break: %d\n\n", n_intv);
    printf("%d :%s", intv[0].total_before, padDigit(intv[0].order));
    for (int i = 1; i < n_intv; i++) {
      printf("%d :%s", intv[i].total_before - intv[i - 1].total_before,
             padDigit(intv[i].order));
    }
    printf("%d\n", total - intv[n_intv - 1].total_before);
    printf("%s<%d>", padDigit(intv[0].total_before), intv[0].order);
    for (int i = 1; i < n_intv; i++) {
      printf("%s<%d>",
             padDigit(intv[i].total_before - intv[i - 1].total_before),
             intv[i].order);
    }
    printf("\n\n");
    qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_length_max);
    for (int i = 0; i < n_intv; i++) {
      printf("<%d> %dms [%02d:%02d:%03d, %02d:%02d:%03d]\n", intv[i].order,
             intv[i].length, intv[i].head / 60000,
             (intv[i].head % 60000) / 1000, intv[i].head % 1000,
             (intv[i].head + intv[i].length) / 60000,
             ((intv[i].head + intv[i].length) % 60000) / 1000,
             (intv[i].head + intv[i].length) % 1000);
    }
  }

  else {  // example: N -ln / -1,2,3 -ln
    int N = 0;
    bool isSelected = 0, isLN = 0;
    for (int i = 2; i < argc; i++) {
      if (isdigit(argv[i][0])) {
        N = min(atoi(argv[i]) - 1, n_intv);
      } else if (argv[i][0] == '-' && isdigit(argv[i][1])) {
        isSelected = 1;
        memset(selected, 0, sizeof(selected));
        get_selected(argv[i] + 1, selected);
      } else if (argv[i][0] == '-' && argv[i][1] == 'l' && argv[i][2] == 'n') {
        isLN = 1;
      } else {
        error_exit("Invalid arguments\n");
      }
    }

    if (N > 0 && isSelected)
      error_exit("Invalid arguments\n");  // 不能同时出现 N 和 -1,2,3

    if (N > 0) {
      memset(selected, 0, sizeof(selected));
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_length_max);
      for (int i = 0; i < N; i++) selected[intv[i].order] = 1;
    }

    qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_order_min);

    int last_total_before = 0;
    printf("Total: ");
    for (int i = 0; i < n_intv; i++) {
      if (selected[intv[i].order] == 1) {
        printf("%d, ", intv[i].total_before - last_total_before);
        last_total_before = intv[i].total_before;
      }
    }
    printf("%d\n", total - last_total_before);

    if (isLN) {
      int last_totalLN_before = 0;
      printf("LongN: ");
      for (int i = 0; i < n_intv; i++) {
        if (selected[intv[i].order] == 1) {
          printf("%d, ", intv[i].totalLN_before - last_totalLN_before);
          last_totalLN_before = intv[i].totalLN_before;
        }
      }
      printf("%d\n", totalLN - last_totalLN_before);
    }
  }

  return 0;
}
