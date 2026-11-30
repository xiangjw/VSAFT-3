! Run-time size for the hard-data, pumping and boundary-head arrays (was a
! fixed parameter maxnd=20000). Every record in those input files takes at
! least one line, and merged time lists (pumping times plus observation times)
! can hold up to twice the records, so twice the total line count is enough.
module sle_dims
  implicit none
  integer :: maxnd = 0
contains
  subroutine set_maxnd()
    character(len=*), parameter :: files(5) = [character(len=16) :: &
      'hard.dat', 'pumpinput.dat', 'BCHinput.dat', 'InvObs.dat', 'obwell.dat']
    integer :: i, total
    total = 0
    do i = 1, size(files)
      total = total + count_lines(trim(files(i)))
    end do
    maxnd = 2 * total + 16
  end subroutine set_maxnd

  ! Make a(1:n) addressable, keeping existing values; new slots are zero.
  ! Grows geometrically so per-element calls stay cheap.
  subroutine ensure_int(a, n)
    integer, allocatable, intent(inout) :: a(:)
    integer, intent(in) :: n
    integer, allocatable :: t(:)
    integer :: m
    if (.not. allocated(a)) allocate(a(0))
    if (n <= size(a)) return
    m = max(n, 2 * size(a))
    allocate(t(m))
    t = 0
    t(1:size(a)) = a
    call move_alloc(t, a)
  end subroutine ensure_int

  subroutine ensure_real(a, n)
    real(8), allocatable, intent(inout) :: a(:)
    integer, intent(in) :: n
    real(8), allocatable :: t(:)
    integer :: m
    if (.not. allocated(a)) allocate(a(0))
    if (n <= size(a)) return
    m = max(n, 2 * size(a))
    allocate(t(m))
    t = 0
    t(1:size(a)) = a
    call move_alloc(t, a)
  end subroutine ensure_real

  integer function count_lines(name)
    character(len=*), intent(in) :: name
    integer :: u, ios
    count_lines = 0
    open(newunit=u, file=name, status='old', action='read', iostat=ios)
    if (ios /= 0) return
    do
      read(u, '(A)', iostat=ios)
      if (ios /= 0) exit
      count_lines = count_lines + 1
    end do
    close(u)
  end function count_lines
end module sle_dims
