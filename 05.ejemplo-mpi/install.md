# Instalar MPI

bash
sudo apt update
sudo apt upgrade

# Instalar MPI

sudo apt update
sudo apt install libopenmpi-dev
sudo apt install (otra forma de instalar mpi)

# Verficar la versión

mpiexec --version
mpicc --version

(depende de los nucleos que tengas el valor despues de n, debe ser menor)
mpiexec -n 4 hostname

# Ejemplo de ejecución:
labcom@labcom-ThinkStation-P3-Tiny:~/Documentos/Paralela/05.ejemplo-mpi/build/Debug$ mpiexec -n 4 ./ejemplo-mpi
buenas
buenas
buenas
buenas
Hello from rank 2 of 4
Hello from rank 1 of 4
Hello from rank 0 of 4
Hello from rank 3 of 4