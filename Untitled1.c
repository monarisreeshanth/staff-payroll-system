/*
 * Staff Payroll System (C-021)
 * - Stores employee details
 * - Calculates Basic, DA, HRA, PF, Tax
 * - Prints monthly payslip for every employee
 * - Level up: pointer to structure passed to functions,
 *             department-wise salary total
 */
#include <stdio.h>
#include <string.h>

#define MAX_EMP   100
#define MAX_DEPT  20
#define NAME_LEN  50
#define DEPT_LEN  30

#define DA_RATE   0.50   /* 50% of basic */
#define HRA_RATE  0.20   /* 20% of basic */
#define PF_RATE   0.12   /* 12% of basic */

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
    double net;
} Employee;

/* Simple slab-based monthly income tax on gross (illustrative) */
double calcTax(double gross)
{
    if (gross <= 25000)  return 0.0;
    if (gross <= 50000)  return (gross - 25000) * 0.05;
    if (gross <= 100000) return 1250 + (gross - 50000) * 0.10;
    return 6250 + (gross - 100000) * 0.20;
}

/* Takes pointer to structure */
void inputEmployee(Employee *e)
{
    printf("Employee ID    : ");
    scanf("%d", &e->id);
    getchar();                                  /* consume newline */
    printf("Name           : ");
    fgets(e->name, NAME_LEN, stdin);
    e->name[strcspn(e->name, "\n")] = '\0';
    printf("Department     : ");
    fgets(e->dept, DEPT_LEN, stdin);
    e->dept[strcspn(e->dept, "\n")] = '\0';
    printf("Basic Pay (Rs.): ");
    scanf("%lf", &e->basic);
}

void calculateSalary(Employee *e)
{
    e->da    = e->basic * DA_RATE;
    e->hra   = e->basic * HRA_RATE;
    e->gross = e->basic + e->da + e->hra;
    e->pf    = e->basic * PF_RATE;
    e->tax   = calcTax(e->gross);
    e->net   = e->gross - e->pf - e->tax;
}

void printPayslip(const Employee *e, const char *month)
{
    printf("\n==============================================\n");
    printf("              PAYSLIP - %s\n", month);
    printf("==============================================\n");
    printf("Emp ID     : %d\n", e->id);
    printf("Name       : %s\n", e->name);
    printf("Department : %s\n", e->dept);
    printf("----------------------------------------------\n");
    printf("Basic Pay  : %12.2f\n", e->basic);
    printf("DA (50%%)   : %12.2f\n", e->da);
    printf("HRA (20%%)  : %12.2f\n", e->hra);
    printf("Gross Pay  : %12.2f\n", e->gross);
    printf("----------------------------------------------\n");
    printf("PF (12%%)   : %12.2f\n", e->pf);
    printf("Tax        : %12.2f\n", e->tax);
    printf("----------------------------------------------\n");
    printf("NET SALARY : %12.2f\n", e->net);
    printf("==============================================\n");
}

/* Department-wise net salary total */
void departmentTotals(const Employee *emp, int n)
{
    char   depts[MAX_DEPT][DEPT_LEN];
    double totals[MAX_DEPT] = {0};
    int    count[MAX_DEPT]  = {0};
    int    d = 0, i, j;

    for (i = 0; i < n; i++) {
        for (j = 0; j < d; j++)
            if (strcmp(depts[j], emp[i].dept) == 0)
                break;
        if (j == d && d < MAX_DEPT) {            /* new department */
            strcpy(depts[d], emp[i].dept);
            d++;
        }
        if (j < MAX_DEPT) {
            totals[j] += emp[i].net;
            count[j]++;
        }
    }

    printf("\n------ DEPARTMENT-WISE SALARY TOTAL ------\n");
    printf("%-20s %-10s %15s\n", "Department", "Employees", "Total Net Pay");
    for (i = 0; i < d; i++)
        printf("%-20s %-10d %15.2f\n", depts[i], count[i], totals[i]);
}

int main(void)
{
    Employee emp[MAX_EMP];
    char month[20];
    int n, i;

    printf("===== STAFF PAYROLL SYSTEM =====\n");
    printf("Enter month and year (e.g. December 2026): ");
    fgets(month, sizeof(month), stdin);
    month[strcspn(month, "\n")] = '\0';

    printf("Number of employees (max %d): ", MAX_EMP);
    scanf("%d", &n);
    if (n < 1 || n > MAX_EMP) {
        printf("Invalid number of employees.\n");
        return 1;
    }

    for (i = 0; i < n; i++) {
        printf("\n--- Employee %d ---\n", i + 1);
        inputEmployee(&emp[i]);
        calculateSalary(&emp[i]);
    }

    for (i = 0; i < n; i++)
        printPayslip(&emp[i], month);

    departmentTotals(emp, n);

    printf("\nPress Enter to exit...");
    getchar();
    getchar();
    return 0;
}
