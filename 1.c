/*
 * STAFF PAYROLL SYSTEM  (C-021)  -  PPS Hackathon
 *
 * Features
 *  - Menu driven, input validation, duplicate-ID check
 *  - Earnings : Basic, DA (50%), HRA (20%)  -> Gross
 *  - Deductions: PF (12% of basic), Income Tax (slab based) -> Total deductions
 *  - Net salary, monthly payslip for every employee
 *  - Pointer-to-structure used to pass employees to all functions
 *  - Department-wise totals (Basic, Gross, PF, Tax, Net) + grand total
 *  - Save all payslips and the department report to payslips.txt
 *  - Load sample data for quick demo
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_EMP   100
#define MAX_DEPT  20
#define NAME_LEN  50
#define DEPT_LEN  30

#define DA_RATE   0.50    /* 50% of basic */
#define HRA_RATE  0.20    /* 20% of basic */
#define PF_RATE   0.12    /* 12% of basic */

typedef struct {
    int    id;
    char   name[NAME_LEN];
    char   dept[DEPT_LEN];
    double basic;
    double da;
    double hra;
    double gross;
    double pf;
    double tax;
    double totalDed;
    double net;
} Employee;

typedef struct {
    char   name[DEPT_LEN];
    int    count;
    double basic, gross, pf, tax, net;
} DeptSummary;

/* ---------------------------- input helpers ---------------------------- */

static void trim(char *s)
{
    size_t len = strlen(s), start = 0;
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start) memmove(s, s + start, strlen(s + start) + 1);
}

static void readLine(const char *prompt, char *buf, size_t size)
{
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, (int)size, stdin)) {      /* EOF */
            printf("\nInput closed. Exiting.\n");
            exit(0);
        }
        if (!strchr(buf, '\n')) {                 /* line too long: flush */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        trim(buf);
        if (buf[0]) return;
        printf("  Input cannot be empty.\n");
    }
}

static int readInt(const char *prompt, int min, int max)
{
    char buf[64], *end;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        long v = strtol(buf, &end, 10);
        if (*end == '\0' && v >= min && v <= max) return (int)v;
        printf("  Enter a whole number between %d and %d.\n", min, max);
    }
}

static double readDouble(const char *prompt, double min)
{
    char buf[64], *end;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        double v = strtod(buf, &end);
        if (*end == '\0' && v >= min) return v;
        printf("  Enter a number >= %.2f.\n", min);
    }
}

static int sameText(const char *a, const char *b)   /* case-insensitive */
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* ---------------------------- payroll logic ---------------------------- */

/* Monthly income tax slabs, applied on taxable income (gross - PF) */
static double calcTax(double taxable)
{
    if (taxable <= 25000.0)  return 0.0;
    if (taxable <= 50000.0)  return (taxable - 25000.0) * 0.05;
    if (taxable <= 100000.0) return 1250.0 + (taxable - 50000.0) * 0.10;
    return 6250.0 + (taxable - 100000.0) * 0.20;
}

/* Pointer to structure: fills DA, HRA, gross, PF, tax, deductions, net */
static void calculateSalary(Employee *e)
{
    e->da       = e->basic * DA_RATE;
    e->hra      = e->basic * HRA_RATE;
    e->gross    = e->basic + e->da + e->hra;
    e->pf       = e->basic * PF_RATE;
    e->tax      = calcTax(e->gross - e->pf);
    e->totalDed = e->pf + e->tax;
    e->net      = e->gross - e->totalDed;
}

static const Employee *findById(const Employee *emp, int n, int id)
{
    for (int i = 0; i < n; i++)
        if (emp[i].id == id) return &emp[i];
    return NULL;
}

static void addEmployee(Employee *emp, int *n)
{
    if (*n >= MAX_EMP) {
        printf("  Employee limit (%d) reached.\n", MAX_EMP);
        return;
    }
    Employee *e = &emp[*n];                       /* pointer to structure */
    int id;
    for (;;) {
        id = readInt("Employee ID (number)  : ", 1, 999999);
        if (!findById(emp, *n, id)) break;
        printf("  ID %d already exists.\n", id);
    }
    e->id = id;
    readLine("Name                  : ", e->name, sizeof e->name);
    readLine("Department            : ", e->dept, sizeof e->dept);
    e->basic = readDouble("Basic pay (Rs.)       : ", 1.0);
    calculateSalary(e);
    (*n)++;
    printf("  Employee added. Net salary = Rs. %.2f\n", e->net);
}

static void loadSample(Employee *emp, int *n)
{
    static const struct { int id; const char *name, *dept; double basic; } s[] = {
        {101, "Ravi Kumar",    "CSE",        30000},
        {102, "Anu Sharma",    "HR",         60000},
        {103, "Meena Iyer",    "CSE",        85000},
        {104, "Suresh Reddy",  "Accounts",   42000},
        {105, "Kavya Nair",    "Accounts",   28000},
        {106, "Imran Khan",    "Maintenance",18000}
    };
    for (size_t i = 0; i < sizeof s / sizeof s[0]; i++) {
        if (*n >= MAX_EMP || findById(emp, *n, s[i].id)) continue;
        Employee *e = &emp[*n];
        e->id = s[i].id;
        strcpy(e->name, s[i].name);
        strcpy(e->dept, s[i].dept);
        e->basic = s[i].basic;
        calculateSalary(e);
        (*n)++;
    }
    printf("  Sample employees loaded (total now %d).\n", *n);
}

/* ---------------------------- output ---------------------------------- */

static void printPayslip(FILE *out, const Employee *e, const char *month)
{
    fprintf(out, "\n==============================================\n");
    fprintf(out, "   PAYSLIP FOR %s\n", month);
    fprintf(out, "==============================================\n");
    fprintf(out, "Emp ID      : %d\n", e->id);
    fprintf(out, "Name        : %s\n", e->name);
    fprintf(out, "Department  : %s\n", e->dept);
    fprintf(out, "----------------------------------------------\n");
    fprintf(out, "EARNINGS\n");
    fprintf(out, "  Basic Pay         : %12.2f\n", e->basic);
    fprintf(out, "  DA  (%2.0f%% of basic): %12.2f\n", DA_RATE * 100, e->da);
    fprintf(out, "  HRA (%2.0f%% of basic): %12.2f\n", HRA_RATE * 100, e->hra);
    fprintf(out, "  Gross Pay         : %12.2f\n", e->gross);
    fprintf(out, "----------------------------------------------\n");
    fprintf(out, "DEDUCTIONS\n");
    fprintf(out, "  PF  (%2.0f%% of basic): %12.2f\n", PF_RATE * 100, e->pf);
    fprintf(out, "  Income Tax        : %12.2f\n", e->tax);
    fprintf(out, "  Total Deductions  : %12.2f\n", e->totalDed);
    fprintf(out, "----------------------------------------------\n");
    fprintf(out, "NET SALARY (Rs.)    : %12.2f\n", e->net);
    fprintf(out, "==============================================\n");
}

static void departmentTotals(FILE *out, const Employee *emp, int n)
{
    DeptSummary d[MAX_DEPT];
    DeptSummary grand = { "GRAND TOTAL", 0, 0, 0, 0, 0, 0 };
    int nd = 0;

    for (int i = 0; i < n; i++) {
        int j;
        for (j = 0; j < nd; j++)
            if (sameText(d[j].name, emp[i].dept)) break;
        if (j == nd) {
            if (nd == MAX_DEPT) continue;
            memset(&d[nd], 0, sizeof d[nd]);
            strcpy(d[nd].name, emp[i].dept);
            nd++;
        }
        d[j].count++;
        d[j].basic += emp[i].basic;
        d[j].gross += emp[i].gross;
        d[j].pf    += emp[i].pf;
        d[j].tax   += emp[i].tax;
        d[j].net   += emp[i].net;
    }

    fprintf(out, "\n================ DEPARTMENT-WISE SALARY TOTAL ================\n");
    fprintf(out, "%-14s %4s %11s %11s %9s %9s %11s\n",
            "Department", "Emp", "Basic", "Gross", "PF", "Tax", "Net Pay");
    fprintf(out, "--------------------------------------------------------------"
                 "--------\n");
    for (int i = 0; i < nd; i++) {
        fprintf(out, "%-14s %4d %11.2f %11.2f %9.2f %9.2f %11.2f\n",
                d[i].name, d[i].count, d[i].basic, d[i].gross,
                d[i].pf, d[i].tax, d[i].net);
        grand.count += d[i].count;
        grand.basic += d[i].basic;
        grand.gross += d[i].gross;
        grand.pf    += d[i].pf;
        grand.tax   += d[i].tax;
        grand.net   += d[i].net;
    }
    fprintf(out, "--------------------------------------------------------------"
                 "--------\n");
    fprintf(out, "%-14s %4d %11.2f %11.2f %9.2f %9.2f %11.2f\n",
            grand.name, grand.count, grand.basic, grand.gross,
            grand.pf, grand.tax, grand.net);
}

static void saveToFile(const Employee *emp, int n, const char *month)
{
    FILE *fp = fopen("payslips.txt", "w");
    if (!fp) {
        printf("  Could not create payslips.txt\n");
        return;
    }
    for (int i = 0; i < n; i++) printPayslip(fp, &emp[i], month);
    departmentTotals(fp, emp, n);
    fclose(fp);
    printf("  Saved %d payslips and department report to payslips.txt\n", n);
}

/* ---------------------------- main ------------------------------------ */

int main(void)
{
    Employee emp[MAX_EMP];
    int n = 0;
    char month[40];

    printf("========== STAFF PAYROLL SYSTEM ==========\n");
    readLine("Payroll month and year (e.g. December 2026): ", month, sizeof month);

    for (;;) {
        printf("\n---------------- MENU ----------------\n");
        printf(" 1. Add employee\n");
        printf(" 2. Print payslips of all employees\n");
        printf(" 3. Print payslip of one employee (by ID)\n");
        printf(" 4. Department-wise salary total\n");
        printf(" 5. Save payslips to file (payslips.txt)\n");
        printf(" 6. Load sample employees (demo)\n");
        printf(" 0. Exit\n");
        int ch = readInt("Choice: ", 0, 6);

        if (ch == 0) break;

        if (ch == 1) {
            addEmployee(emp, &n);
        } else if (ch == 6) {
            loadSample(emp, &n);
        } else if (n == 0) {
            printf("  No employees yet. Add some first (option 1 or 6).\n");
        } else if (ch == 2) {
            for (int i = 0; i < n; i++) printPayslip(stdout, &emp[i], month);
        } else if (ch == 3) {
            const Employee *e = findById(emp, n, readInt("Employee ID: ", 1, 999999));
            if (e) printPayslip(stdout, e, month);
            else   printf("  Employee not found.\n");
        } else if (ch == 4) {
            departmentTotals(stdout, emp, n);
        } else if (ch == 5) {
            saveToFile(emp, n, month);
        }
    }
    printf("Goodbye!\n");
    return 0;
}
