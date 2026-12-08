from mpi4py import MPI
import numpy as np
import time

comm = MPI.COMM_WORLD
rank = comm.Get_rank()
size = comm.Get_size()

N = 7000
STEPS = 100
ALPHA = 0.01

base_rows = N // size
rem = N % size
local_rows = base_rows + (1 if rank < rem else 0)

u = np.zeros((local_rows + 2, N), dtype=np.float64)
u_new = np.zeros((local_rows + 2, N), dtype=np.float64)
u[:, 0] = 100.0

up = rank - 1 if rank > 0 else MPI.PROC_NULL
down = rank + 1 if rank < size - 1 else MPI.PROC_NULL

recv_up = np.zeros(N, dtype=np.float64)
recv_down = np.zeros(N, dtype=np.float64)
dx2 = 1.0 / (N * N)
dt = ALPHA * dx2 / 4.0

comm.Barrier()
start_time = time.time()

for step in range(STEPS):
    comm.Isend(u[1, :], dest=up, tag=0)
    comm.Irecv(recv_up, source=up, tag=1).Wait()
    comm.Isend(u[local_rows, :], dest=down, tag=1)
    comm.Irecv(recv_down, source=down, tag=0).Wait()

    if up != MPI.PROC_NULL: u[0, :] = recv_up
    if down != MPI.PROC_NULL: u[local_rows+1, :] = recv_down

    u_new[1:-1, 1:-1] = u[1:-1, 1:-1] + dt * (
        (u[0:-2, 1:-1] - 2*u[1:-1, 1:-1] + u[2:, 1:-1]) / dx2 +
        (u[1:-1, 0:-2] - 2*u[1:-1, 1:-1] + u[1:-1, 2:]) / dx2
    )
    u[1:-1, 1:-1] = u_new[1:-1, 1:-1]

end_time = time.time()
local_sum = np.sum(u[1:-1, :])
global_sum = comm.reduce(local_sum, op=MPI.SUM, root=0)

if rank == 0:
    with open("pympi_sum.txt", "w") as f:
        f.write(f"{global_sum:.10f}\n")
    print(f"Python-MPI,{size},{end_time - start_time:.6f},{global_sum:.10f}")
s