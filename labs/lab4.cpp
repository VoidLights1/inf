#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <math.h>

int sort(int A[], int n) {
  int i, i1, i2, s, k, MAXINT = INT_MAX, count = 0;
  for (s = 1; 1; s *= 2) { // Размер группы кратен степени 2
    int nn = n / s;        // Количество групп по s элементов
    if (n % s != 0)
      nn++;              // Остаток – есть неполная группа

    int n1 = nn / 2 * s; // Деление ближе к середине,
    int n2 = n - n1;     // но кратно размеру группы
    if (n1 <= 0 || n2 <= 0)
      return count; // Часть больше целого - выход

    int *B1 = new int[n1], *B2 = new int[n2];
    for (i = 0; i < n1; i++)
      B1[i] = A[i]; // Разделение на части

    for (i = 0; i < n2; i++)
      B2[i] = A[i + n1];

    i1 = i2 = 0;
    for (i = 0, k = 0; i < n; i++) { // Слияние с переходом «скачком»
       // Текущие значения групп; за границей группы — разделитель MAXINT
      int v1 = (i1 == s || k + i1 >= n1) ? MAXINT : B1[k + i1];
      int v2 = (i2 == s || k + i2 >= n2) ? MAXINT : B2[k + i2];

      // Переход к следующей паре групп
      // при обнаружении одновременно двух MAXINT
      if (v1 == MAXINT && v2 == MAXINT) {
        k += s; i1 = 0; i2 = 0;
        v1 = (i1 == s || k + i1 >= n1) ? MAXINT : B1[k + i1];
        v2 = (i2 == s || k + i2 >= n2) ? MAXINT : B2[k + i2];
      }
       if (v1 == MAXINT)      // первая группа исчерпана
        A[i] = B2[k + i2++];
      else if (v2 == MAXINT) // вторая группа исчерпана
        A[i] = B1[k + i1++];
      else {                 // обе группы не пусты — сравнение
        count++;
        if (v1 < v2)
          A[i] = B1[k + i1++];
        else
          A[i] = B2[k + i2++];
      }

     
    }

    delete[] B1;
    delete[] B2;
  }
  return count;
}

int main(){
    int Arr[]={1,4,7,5,8,2}, i=0;
    printf("Before: ");
    for (i = 0; i < 6; i++) printf("%d", Arr[i]);
    int c = sort(Arr,6);
    printf("\nAfter: ");
    for (i = 0; i < 6; i++) printf("%d", Arr[i]);
    printf("\nТрудоёмкость: %d\n", c);
    int sizes[] = {1000, 5000, 10000};
    long long fact[3], theor[3];
    srand(42);
    for (int t = 0; t < 3; t++) {
        int n = sizes[t];
        int *A = new int[n];
        for (i = 0; i < n; i++) A[i] = rand() % 1000000;
        fact[t]  = sort(A, n);
        theor[t] = (long long)(n * log2((double)n)); // оценка N·log2(N)
        delete[] A;
    }
    printf("Предполагаемая трудоёмкость: ");
    for (int t = 0; t < 3; t++) printf("N=%d: %lld   ", sizes[t], theor[t]);
    printf("\nФактическая трудоёмкость:    ");
    for (int t = 0; t < 3; t++) printf("N=%d: %lld   ", sizes[t], fact[t]);
    printf("\n");
    return 0;
}