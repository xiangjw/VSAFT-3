      ! Minimal serial stand-in for mpif.h (no MPI library is linked).
      integer MPI_COMM_WORLD, MPI_INTEGER, MPI_REAL
      integer MPI_DOUBLE_PRECISION, MPI_CHARACTER
      parameter (MPI_COMM_WORLD=0, MPI_INTEGER=1, MPI_REAL=2)
      parameter (MPI_DOUBLE_PRECISION=3, MPI_CHARACTER=4)
