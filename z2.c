#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <string.h>
#include <stdlib.h>

#define N 5
#define MAXN 100
#define K 3
#define COUNT 3

#define STATUS_OK 0
#define STATUS_NO_HISTORY 1
#define STATUS_DIV_ZERO 2

#define STATE_NORMAL 0
#define STATE_ALARM 1
#define STATE_ERROR -1

#define TYPE_MAJORITY 1

typedef struct
{
    int time;
    int type;
    float value;
    int count;
    int duration;
} INCIDENT;

int get_int(void);
float get_float(void);
void test_data(float net[], float api[], float gpu[]);
void input_data(float net[], float api[], float gpu[], int n);
int check_pair(float x);
float calc_q(float a, float b);
int check_state(float q, float lim, int st);
int check_incident(int s_net, int s_api, int s_gpu);
int analyze(float x[], float q[], int st[], int s[],
    int n, int k, float lim);
int find_incidents(int s_net[], int s_api[], int s_gpu[],
    float q_net[], float q_api[], float q_gpu[], int n, INCIDENT inc[]);
void print_data(float net[], float api[], float gpu[], int n);
void print_report(char name[], float x[], float q[], int st[], int s[], int n);
void print_incidents(INCIDENT inc[], int cnt);

int main()
{
    float net[MAXN], api[MAXN], gpu[MAXN];
    float q_net[MAXN], q_api[MAXN], q_gpu[MAXN];
    int st_net[MAXN], st_api[MAXN], st_gpu[MAXN];
    int s_net[MAXN], s_api[MAXN], s_gpu[MAXN];
    INCIDENT inc[MAXN];
    int n, k, m, cnt, er;
    float lim;

    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");

    n = 0;
    k = K;
    lim = 0.8f;
    cnt = 0;
    er = 0;

    puts("Программа контроля облачной инфраструктуры \n");
    puts("Компоненты: NET, API, GPU. Показатель: темп роста Q.\n");

    do
    {
        printf("\nТекущий режим: отсчетов n = %d, шаг k = %d, порог L = %.2f\n", n, k, lim);
        puts("1 - Загрузить тестовый набор варианта 24");
        puts("2 - Ввести временной ряд вручную");
        puts("3 - Настроить шаг k и порог L");
        puts("4 - Выполнить расчет и вывести результаты");
        puts("5 - Показать журнал инцидентов");
        puts("0 - Выход");
        printf("Ваш выбор: ");

        m = get_int();

        switch (m)
        {
        case 1:
            test_data(net, api, gpu);
            n = N;
            cnt = 0;
            er = 0;
            printf("Загружен тестовый набор, отсчетов: %d\n", n);
            print_data(net, api, gpu, n);
            break;

        case 2:
            printf("Введите количество отсчетов (от 1 до %d): ", MAXN);
            n = get_int();
            if (n < 1 || n > MAXN)
            {
                puts("Ошибка: неверное количество отсчетов");
                n = 0;
                break;
            }
            input_data(net, api, gpu, n);
            cnt = 0;
            er = 0;
            printf("Введено отсчетов: %d\n", n);
            print_data(net, api, gpu, n);
            break;

        case 3:
            printf("Введите новый шаг k (от 1 до %d): ", MAXN - 1);
            k = get_int();
            if (k < 1 || k > MAXN - 1)
            {
                puts("Ошибка: неверный шаг k");
                k = K;
                break;
            }
            printf("Введите новый порог L (больше 0): ");
            lim = get_float();
            if (lim <= 0.0f)
            {
                puts("Ошибка: неверный порог L");
                lim = 0.8f;
                break;
            }
            printf("Параметры изменены: k = %d, L = %.2f\n", k, lim);
            break;

        case 4:
            if (n == 0)
            {
                puts("Данные не загружены, выберите пункт 1 или 2");
                break;
            }

            er = analyze(net, q_net, st_net, s_net, n, k, lim);
            er += analyze(api, q_api, st_api, s_api, n, k, lim);
            er += analyze(gpu, q_gpu, st_gpu, s_gpu, n, k, lim);

            cnt = find_incidents(s_net, s_api, s_gpu,
                q_net, q_api, q_gpu, n, inc);

            printf("\nРезультаты анализа: отсчетов %d, шаг k = %d, порог L = %.2f\n", n, k, lim);
            print_report("NET", net, q_net, st_net, s_net, n);
            print_report("API", api, q_api, st_api, s_api, n);
            print_report("GPU", gpu, q_gpu, st_gpu, s_gpu, n);
            printf("Ошибок вычисления формулы: %d\n", er);
            print_incidents(inc, cnt);
            break;

        case 5:
            if (cnt == 0)
            {
                puts("Инцидентов нет. Сначала выполните расчет (пункт 4)");
                break;
            }
            print_incidents(inc, cnt);
            break;

        case 0:
            puts("Завершение работы программы");
            break;

        default:
            puts("Неверный пункт меню");
            break;
        }
    } while (m != 0);

    return 0;
}

int get_int(void)
{
    int a;

    if (scanf("%d", &a) != 1)
    {
        puts("Ошибка ввода целого числа");
        return -1;
    }
    (void)getchar();
    return a;
}

float get_float(void)
{
    float a;

    if (scanf("%f", &a) != 1)
    {
        puts("Ошибка ввода числа");
        return 0.0f;
    }
    (void)getchar();
    return a;
}

void test_data(float net[], float api[], float gpu[])
{
    float a[N] = { 45.5f, 46.0f, 46.5f, 47.0f, 52.9f };
    float b[N] = { 55.6f, 53.6f, 57.0f, 55.0f, 53.0f };
    float c[N] = { 33.9f, 33.1f, 32.4f, 31.6f, 30.9f };
    int i;

    for (i = 0; i < N; i++)
    {
        net[i] = a[i];
        api[i] = b[i];
        gpu[i] = c[i];
    }
}

void input_data(float net[], float api[], float gpu[], int n)
{
    int i;

    for (i = 0; i < n; i++)
    {
        printf("Отсчет %d (NET API GPU): ", i + 1);
        if (scanf("%f %f %f", &net[i], &api[i], &gpu[i]) != 3)
        {
            puts("Ошибка ввода трех чисел");
            return;
        }
        (void)getchar();
    }
}

int check_pair(float x)
{
    if (x == 0.0f)
    {
        return STATUS_DIV_ZERO;
    }
    return STATUS_OK;
} 

float calc_q(float a, float b)
{
    return a / b;
}

int check_state(float q, float lim, int st)
{
    if (st == STATUS_NO_HISTORY)
    {
        return STATE_NORMAL;
    }
    if (st != STATUS_OK)
    {
        return STATE_ERROR;
    }
    if (q > lim || q < -lim)
    {
        return STATE_ALARM;
    }
    return STATE_NORMAL;
}

int check_incident(int s_net, int s_api, int s_gpu)
{
    int alarm;

    alarm = 0;

    if (s_net == STATE_ALARM)
    {
        alarm++;
    }
    if (s_api == STATE_ALARM)
    {
        alarm++;
    }
    if (s_gpu == STATE_ALARM)
    {
        alarm++;
    }

    if (2 * alarm > COUNT)
    {
        return 1;
    }
    return 0;
}

int analyze(float x[], float q[], int st[], int s[],
    int n, int k, float lim)
{
    int i, er;

    er = 0;

    for (i = 0; i < n; i++)
    {
        if (i < k)
        {
            st[i] = STATUS_NO_HISTORY;
            q[i] = 0.0f;
            s[i] = STATE_NORMAL;
        }
        else
        {
            st[i] = check_pair(x[i - k]);

            if (st[i] == STATUS_OK)
            {
                q[i] = calc_q(x[i], x[i - k]);
            }
            else
            {
                q[i] = 0.0f;
                er++;
            }

            s[i] = check_state(q[i], lim, st[i]);
        }
    }

    return er;
}

int find_incidents(int s_net[], int s_api[], int s_gpu[],
    float q_net[], float q_api[], float q_gpu[], int n, INCIDENT inc[])
{
    int i, cnt, alarm;
    float value, m;

    cnt = 0;

    for (i = 0; i < n; i++)
    {
        alarm = 0;

        if (s_net[i] == STATE_ALARM)
        {
            alarm++;
        }
        if (s_api[i] == STATE_ALARM)
        {
            alarm++;
        }
        if (s_gpu[i] == STATE_ALARM)
        {
            alarm++;
        }

        if (check_incident(s_net[i], s_api[i], s_gpu[i]))
        {
            value = 0.0f;

            if (s_net[i] == STATE_ALARM)
            {
                m = q_net[i];
                if (m < 0)
                {
                    m = -m;
                }
                if (m > value)
                {
                    value = m;
                }
            }
            if (s_api[i] == STATE_ALARM)
            {
                m = q_api[i];
                if (m < 0)
                {
                    m = -m;
                }
                if (m > value)
                {
                    value = m;
                }
            }
            if (s_gpu[i] == STATE_ALARM)
            {
                m = q_gpu[i];
                if (m < 0)
                {
                    m = -m;
                }
                if (m > value)
                {
                    value = m;
                }
            }

            inc[cnt].time = i + 1;
            inc[cnt].type = TYPE_MAJORITY;
            inc[cnt].value = value;
            inc[cnt].count = alarm;
            inc[cnt].duration = 1;

            if (cnt > 0 && inc[cnt - 1].time == i)
            {
                inc[cnt].duration = inc[cnt - 1].duration + 1;
                inc[cnt - 1].duration = inc[cnt].duration;
            }

            cnt++;
        }
    }

    return cnt;
}

void print_data(float net[], float api[], float gpu[], int n)
{
    int i;

    puts("\nИсходные данные:");
    printf("%-8s %-10s %-10s %-10s\n", "Отсчет", "NET", "API", "GPU");

    for (i = 0; i < n; i++)
    {
        printf("%-8d %-10.2f %-10.2f %-10.2f\n", i + 1, net[i], api[i], gpu[i]);
    }
}

void print_report(char name[], float x[], float q[], int st[], int s[], int n)
{
    int i;

    printf("\nКомпонент %s:\n", name);
    printf("%-8s %-10s %-14s %-12s\n", "Отсчет", "Значение", "Q", "Состояние");

    for (i = 0; i < n; i++)
    {
        printf("%-8d %-10.2f ", i + 1, x[i]);

        if (st[i] == STATUS_NO_HISTORY)
        {
            printf("%-14s ", "--- (i < k)");
        }
        else if (st[i] == STATUS_DIV_ZERO)
        {
            printf("%-14s ", "ОШИБКА (деление)");
        }
        else
        {
            printf("%-14.4f ", q[i]);
        }

        if (s[i] == STATE_ALARM)
        {
            puts("ТРЕВОГА");
        }
        else if (s[i] == STATE_ERROR)
        {
            puts("ОШИБКА");
        }
        else
        {
            puts("НОРМА");
        }
    }
}

void print_incidents(INCIDENT inc[], int cnt)
{
    int i;

    puts("\nЖурнал инцидентов (правило: большинство компонентов в ТРЕВОГЕ)");

    if (cnt == 0)
    {
        puts("Инцидентов не обнаружено");
        return;
    }

    for (i = 0; i < cnt; i++)
    {
        printf("Отсчет %d: тип %d, |Q| = %.4f, узлов в тревоге %d, длительность %d\n",
            inc[i].time, inc[i].type, inc[i].value, inc[i].count, inc[i].duration);
    }
}
