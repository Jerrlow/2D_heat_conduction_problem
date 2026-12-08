
#!binbash

# Защита от перегрузки потоками внутри PythonNumPy
export OPENBLAS_NUM_THREADS=1
export OMP_NUM_THREADS=1

RESULT_FILE=results.csv
echo Method,Threads_Processes,Time_Seconds,Checksum  $RESULT_FILE

# Загружаем модули
module purge
module load mpiopenmpi4.1.6gcc11

# Компиляция
gcc -O3 task_reference.c -o task_reference -lm
gcc -O3 -fopenmp task_omp.c -o task_omp -lm
gcc -O3 task_pthreads.c -o task_pthreads -lpthread -lm
mpicc -O3 task_mpi.c -o task_mpi -lm

# Списки потоковпроцессов
CPU_COUNTS=(1 2 4 8 16 32 48)
MPI_COUNTS=(1 2 4 8 16 32 48)

# --- Добавляем замер эталона (seq) ---
echo Запуск замера для последовательной реализации (seq)...
.task_reference  $RESULT_FILE
# -------------------------------------

echo Запуск замеров для OpenMP...
for n in ${CPU_COUNTS[@]}; do
    OMP_NUM_THREADS=$n .task_omp  $RESULT_FILE
done

echo Запуск замеров для Pthreads...
for n in ${CPU_COUNTS[@]}; do
    .task_pthreads $n  $RESULT_FILE
done

echo Запуск замеров для MPI...
for n in ${MPI_COUNTS[@]}; do
    mpiexec --mca btl ^openib -np $n .task_mpi  $RESULT_FILE
done

echo Запуск замеров для Python-MPI...
for n in ${MPI_COUNTS[@]}; do
    mpiexec --mca btl ^openib -np $n .venvbinpython3 task_py_mpi.py  $RESULT_FILE
done

echo Все замеры завершены! Результаты в файле $RESULT_FILE

