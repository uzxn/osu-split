#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GET_BIT(x, n) ((x >> n) & 1)
#define cmp(a, op, b) (strcmp(a, b) op 0)
#define ncmp(a, op, b) (strncmp(a, b, strlen(b)) op 0)
#define error(...) fprintf(stderr, "[ERROR] " __VA_ARGS__)
#define STR_SIZE (1 << 12)
#define COUNT_MAX (1 << 20)
typedef char string[STR_SIZE];

FILE* in;
int cur;
int total, totalLN, n_intv;
int head, tail, type;
bool afterHitObjects;
bool selected[COUNT_MAX];
string str;

int min(int a, int b) { return a < b ? a : b; }
int max(int a, int b) { return a > b ? a : b; }

struct object {
  int head, tail;
} obj[COUNT_MAX];

struct segment {
  int head, tail;
  int count, countLN;
} merged[COUNT_MAX];

struct interval {
  int order;
  int total_before, totalLN_before;
  int length;
} intv[COUNT_MAX];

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

void findInterval(struct object* obj, int n_obj, struct interval* intv,
                  int* n_intv) {
  if (n_obj < 1) return;
  qsort(obj, n_obj, sizeof(struct object), cmp_object_by_head_and_tail_min);

  memset(merged, 0, sizeof(merged));
  int n_merged = 1;

  merged[0].head = obj[0].head;
  merged[0].tail = obj[0].tail;
  merged[0].count = 1;
  merged[0].countLN = (obj[0].head != obj[0].tail);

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
    intv[*n_intv].length = merged[i].head - merged[i - 1].tail;
    (*n_intv)++;
  }
}

char* createSpace(int num) {
  int digit = 0;
  while (num) {
    digit++;
    num /= 10;
  }
  static string space;
  memset(space, 0, sizeof(space));
  while (digit--) {
    strcat(space, " ");
  }
  return space;
}

int main(int argc, char** argv) {
  if (argc < 2) return 0;
  argc--, argv++;

  in = fopen(argv[0], "r");
  if (in == NULL) {
    error("File not found: %s\n", argv[0]);
    return 0;
  }

  cur = 0;
  total = totalLN = n_intv = 0;
  head = type = tail = 0;
  afterHitObjects = 0;
  memset(selected, 0, sizeof(selected));
  memset(str, 0, sizeof(str));
  memset(obj, 0, sizeof(obj));
  memset(intv, 0, sizeof(intv));

  while (fgets(str, STR_SIZE, in) != NULL) {
    if (cmp(str, ==, "\n")) continue;  // 空字符串
    if (cmp(str, ==, "[HitObjects]\n")) {
      afterHitObjects = 1;
      continue;
    }
    if (afterHitObjects) {
      total++;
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

  if (argc == 1) {
    printf("Total: %d (LN %d)\n", total, totalLN);
    printf("Interval: %d\n\n", n_intv);
    printf("%d  : %s", intv[0].total_before, createSpace(intv[0].order));
    for (int i = 1; i < n_intv; i++) {
      printf("%d  : %s", intv[i].total_before - intv[i - 1].total_before,
             createSpace(intv[i].order));
    }
    printf("%d\n", total - intv[n_intv - 1].total_before);
    printf("%s <%d> ", createSpace(intv[0].total_before), intv[0].order);
    for (int i = 1; i < n_intv; i++) {
      printf("%s <%d> ",
             createSpace(intv[i].total_before - intv[i - 1].total_before),
             intv[i].order);
    }
    printf("\n\n");
    qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_length_max);
    for (int i = 0; i < n_intv; i++) {
      printf("<%d> %dms\n", intv[i].order, intv[i].length);
    }
  }

  else if (argc == 2) {
    // example: -1,3,4
    if (argv[1][0] == '-' && isdigit(argv[1][1])) {
      int n = 0;
      for (size_t i = 1; i < strlen(argv[1]); i++) {
        if (isdigit(argv[1][i])) {
          n = n * 10 + argv[1][i] - '0';
        } else {
          selected[n] = 1;
          n = 0;
        }
      }
      selected[n] = 1;
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_order_min);
      int last_total_before = 0;
      for (int i = 0; i < n_intv; i++) {
        if (selected[intv[i].order] == 1) {
          printf("%d\n", intv[i].total_before - last_total_before);
          last_total_before = intv[i].total_before;
        }
      }
      printf("%d\n", total - last_total_before);
    }

    // example: 4
    else if (isdigit(argv[1][0])) {
      int n = 0;
      sscanf(argv[1], "%d", &n);
      n = min(n - 1, n_intv);
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_length_max);
      for (int i = 0; i < n; i++) {
        selected[intv[i].order] = 1;
      }
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_order_min);
      int last_total_before = 0;
      for (int i = 0; i < n_intv; i++) {
        if (selected[intv[i].order] == 1) {
          printf("%d\n", intv[i].total_before - last_total_before);
          last_total_before = intv[i].total_before;
        }
      }
      printf("%d\n", total - last_total_before);
    }

    else {
      error("Invalid arguments\n");
    }
  }

  else if (argc == 3) {
    // example: -1,3,4 -ln
    if (argv[1][0] == '-' && isdigit(argv[1][1]) && cmp(argv[2], ==, "-ln")) {
      int n = 0;
      for (size_t i = 1; i < strlen(argv[1]); i++) {
        if (isdigit(argv[1][i])) {
          n = n * 10 + argv[1][i] - '0';
        } else {
          selected[n] = 1;
          n = 0;
        }
      }
      selected[n] = 1;
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_order_min);
      int last_total_before = 0, last_totalLN_before = 0;
      for (int i = 0; i < n_intv; i++) {
        if (selected[intv[i].order] == 1) {
          printf("%d %d\n", intv[i].total_before - last_total_before,
                 intv[i].totalLN_before - last_totalLN_before);
          last_total_before = intv[i].total_before;
          last_totalLN_before = intv[i].totalLN_before;
        }
      }
      printf("%d %d\n", total - last_total_before,
             totalLN - last_totalLN_before);
    }

    // example: 4 -ln
    else if (isdigit(argv[1][0]) && cmp(argv[2], ==, "-ln")) {
      int n = 0;
      sscanf(argv[1], "%d", &n);
      n = min(n - 1, n_intv);
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_length_max);
      for (int i = 0; i < n; i++) {
        selected[intv[i].order] = 1;
      }
      qsort(intv, n_intv, sizeof(struct interval), cmp_interval_by_order_min);
      int last_total_before = 0, last_totalLN_before = 0;
      for (int i = 0; i < n_intv; i++) {
        if (selected[intv[i].order] == 1) {
          printf("%d %d\n", intv[i].total_before - last_total_before,
                 intv[i].totalLN_before - last_totalLN_before);
          last_total_before = intv[i].total_before;
          last_totalLN_before = intv[i].totalLN_before;
        }
      }
      printf("%d %d\n", total - last_total_before,
             totalLN - last_totalLN_before);
    }

    else {
      error("Invalid arguments\n");
    }
  }

  else {
    error("Invalid arguments\n");
  }

  return 0;
}
