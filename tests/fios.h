// Os fios do app nos testes: os scripts incluem isto em tudo (-include) e o
// pthread_create do app vira conta_create (tests/fios.c). O relogio dos testes e
// de mentira; os fios nao. Com a conta deles, o teste espera os que estao
// trabalhando, e o resultado nao depende da pressa da maquina.
#pragma once
#include <pthread.h>
int  conta_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *p);
void assentar(void);                 // espera os fios acabarem, menos os presos de proposito
void fio_preso(const int *enquanto); // dentro de um fio: fica parado ate *enquanto virar 0
void fio_mudar(int *v, int valor);   // muda o que um fio preso espera
#define pthread_create conta_create
