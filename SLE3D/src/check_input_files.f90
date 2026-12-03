! Runs the solver's own input check on the Input files in the current directory, the
! same way nuli does: check_input2 supplies function.dat's ModDims23, then check_input.
! flag is 1 when check_input found an error (it also writes O-error message.dat), else 0.
subroutine check_input_files(flag)
  integer :: flag, dims
  external :: printmessage
  call check_input2(dims)
  open(777, file='function.dat')
  read(777, *) dims
  close(777)
  flag = 0
  open(5, file='O-printmessage.dat')
  call check_input(flag, printmessage, dims)
  close(5)
end subroutine check_input_files
