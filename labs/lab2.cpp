#include <stdio.h>
#include <math.h>

#define EPS      1e-6 //точность: с запасом для 4 знаков после запятой
#define X_START  0.1
#define X_END    0.9
#define X_STEP   0.1

double control_value(double x)
{
    return 0.5 * log(1.0 / tan(x / 2.0)); //ln(ctg(x/2)) / 2 = 0.5 * ln(1 / tg(x/2))
}




double series_sum(double x, double eps, int *n_out, double *last_term, double *last_bound) // Вычисление суммы ряда
{
    double c = cos(x); //старт при k=1: cos((2*1-1)*x) = cos(x)
    double s = sin(x); //тоже самое

    // cos(2x) и sin(2x) нужны для рекуррентного перехода
    double c2 = cos(2.0 * x); //шаг по углу: cos(2x) не меняется, поэтому считаем один раз
    double s2 = sin(2.0 * x); //sin(2x) тоже

    double sum = 0.0;
    int k = 1;

    for (;;) { //бесконечный for
        int m = 2 * k - 1; //нечётный знаменатель
        double term = c / (double)m; //текущее слагаемое ряда
        double bound = 1.0 / (double)m; //мажоранта: |term| <= bound = 1/(2k-1)

        sum += term; // добавляем ДО проверки: последний член тоже входит в сумму

        // Косинус может случайно стать близким к нулю, поэтому проверяем максимальную границу слагаемого 1/(2k-1), а не сам член ряда.
        // Поэтому стоп по гарантированной границе 1/(2k-1), а не по самому term.
        if (bound < eps) {
            *n_out = k; //число слагаемых n;
            *last_term = term; //последнее фактически добавленное слагаемое
            *last_bound = bound; //сохранение мажоранты 1/(2n-1) для |a_n|
            return sum;
        }

        /*
         * Переход к следующему нечётному углу:
         * (2(k+1)-1)x = (2k-1)x + 2x.
         *
         * Используем формулы сложения:
         * cos(a + 2x) = cos(a)cos(2x) - sin(a)sin(2x)
         * sin(a + 2x) = sin(a)cos(2x) + cos(a)sin(2x)
         */
        // c_next/s_next, а не c/s, потому что обе формулы используют СТАРЫЕ c и s.
        // Если записать c = ...; s = c*c2 + s*s2; — второе s посчитается от нового c.
        double c_next = c * c2 - s * s2;
        double s_next = s * c2 + c * s2;

        c = c_next;
        s = s_next;
        ++k;
    }
}

int main(void)
{
    // Sum — сумма ряда, Control — контрольная функция, Diff — их разность,
    // n — сколько членов просуммировали, Last term/Bound — последний член и его граница
    printf("x\tSum\t\tControl\t\tDiff\t\tn\tLast term\tBound\n");
    printf("--------------------------------------------------------------------------\n");
    // +1e-9 — страховка: 0.1 в double не точно, без неё x=0.9 может не выполниться
    for (double x = X_START; x <= X_END + 1e-9; x += X_STEP) {
        int n;
        double last_term, last_bound;

        double sum = series_sum(x, EPS, &n, &last_term, &last_bound);
        double ctrl = control_value(x);

        printf("%.1f\t%.6f\t%.6f\t%.2e\t%d\t%.2e\t\t%.2e\n",
               x, sum, ctrl, sum - ctrl, n, last_term, last_bound);
    }

    return 0;
}