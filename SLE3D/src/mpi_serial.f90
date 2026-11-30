! Serial no-op stubs: the solver always runs with nprocs=1, myrank=0.
subroutine mpi_barrier(comm, ierr)
  integer :: comm, ierr
  ierr = 0
end subroutine mpi_barrier

subroutine mpi_bcast(buf, count, dtype, root, comm, ierr)
  integer :: count, dtype, root, comm, ierr
  ierr = 0
end subroutine mpi_bcast
