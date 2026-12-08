
#!/bin/bash
echo "=== ТЕСТЫ КОРРЕКТНОСТИ ==="

module purge
module load mpi/openmpi/4.1.6/gcc/11

# Компиляция
gcc -O3 task_reference.c -o task_reference -lm
gcc -O3 -fopenmp task_omp.c -o task_omp -lm
gcc -O3 task_pthreads.c -o task_pthreads -lpthread -lm
mpicc -O3 task_mpi.c -o task_mpi -lm

echo "Запуск эталона..."
./task_reference > /dev/null
REF_SUM=$(cat reference_sum.txt)
echo "Эталонная сумма: $REF_SUM"

# Улучшенная функция проверки (порог 0.1%)
check() {
    local NAME=$1
    local FILE=$2
    local ACTUAL=$(cat $FILE)

    local RESULT=$(awk -v a="$REF_SUM" -v b="$ACTUAL" 'BEGIN {
        diff = (a > b) ? a - b : b - a;
        # Порог: 1e-3 (0.1% от эталонной суммы)
        if (diff <= a * 1e-3) print "PASS|" diff;
        else print "FAIL|" diff;
    }')

    local STATUS=$(echo $RESULT | cut -d'|' -f1)
    local DIFF=$(echo $RESULT | cut -d'|' -f2)

    if [ "$STATUS" == "PASS" ]; then
        echo "[$NAME] PASS (Разница: $DIFF)"
    else
        echo "[$NAME] FAIL! Разница: $DIFF (Ожидалось: $REF_SUM, Получено: $ACTUAL)"
    fi
}

echo "Тестирование OpenMP (4 потока)..."
OMP_NUM_THREADS=4 ./task_omp > /dev/null
check "OpenMP" "omp_sum.txt"

echo "Тестирование Pthreads (4 потока)..."
./task_pthreads 4 > /dev/null
check "Pthreads" "pthreads_sum.txt"

echo "Тестирование MPI (4 процесса)..."
mpiexec --mca btl ^openib -np 4 ./task_mpi > /dev/null
check "MPI" "mpi_sum.txt"

echo "Тестирование Python-MPI (4 процесса)..."
mpiexec --mca btl ^openib -np 4 -mca orte_base_help_aggregate 0 .venv/bin/python3 task_py_mpi.py > /dev/null
check "Python-MPI" "pympi_sum.txt"

echo "=== ТЕСТЫ ЗАВЕРШЕНЫ ==="