! Solver backend selection. SLE_SOLVER=mkl selects Intel MKL (LAPACK dpotrf,
! PARDISO); any other value (or unset) keeps the original Fortran code.
! Temporary: remove the switch and legacy routines once MKL is accepted.
module sle_solver
  implicit none

  ! PARDISO state, kept between calls so the symbolic analysis (and, for
  ! repeated right-hand sides, the factorisation) is reused.
  logical, save :: pd_have = .false.
  integer(8), save :: pd_pt(64) = 0
  integer, save :: pd_iparm(64) = 0
  integer, allocatable, save :: pd_ia(:), pd_ja(:)
  real(8), allocatable, save :: pd_a(:)
contains

  logical function use_mkl()
    character(len=16) :: val
    integer :: st
    ! Read on every call: the GUI changes SLE_SOLVER between runs in one process.
    call get_environment_variable('SLE_SOLVER', val, status=st)
    use_mkl = (st == 0 .and. trim(adjustl(val)) == 'mkl')
  end function use_mkl

  ! Lower Cholesky factor L of symmetric positive-definite a (lower triangle
  ! used). L is zero above the diagonal, as in the legacy code. info /= 0 if
  ! a is not positive definite.
  subroutine chol_mkl(a, n, L, info)
    integer, intent(in) :: n
    real(8), intent(in) :: a(n,n)
    real(8), intent(out) :: L(n,n)
    integer, intent(out) :: info
    integer :: i, j
    external dpotrf
    if (n < 1) then
      info = 1
      return
    endif
    L = a
    call dpotrf('L', n, L, n, info)
    do j = 1, n
      do i = 1, j-1
        L(i,j) = 0d0
      enddo
    enddo
  end subroutine chol_mkl

  ! Same result as the legacy tail: a(i,j) = L(j,i) for i <= j, zero below.
  subroutine chol_store_u(a, n, L)
    integer, intent(in) :: n
    real(8), intent(out) :: a(n,n)
    real(8), intent(in) :: L(n,n)
    integer :: i, j
    a = 0d0
    do j = 1, n
      do i = 1, j
        a(i,j) = L(j,i)
      enddo
    enddo
  end subroutine chol_store_u

  subroutine pd_release()
    integer :: perm(1), err, n1, ia1(2), ja1(1)
    real(8) :: d(1)
    external pardiso
    if (pd_have) then
      perm = 0
      d = 0d0
      n1 = 1
      ia1 = 1
      ja1 = 1
      call pardiso(pd_pt, 1, 1, 11, -1, n1, d, ia1, ja1, perm, 1, &
                   pd_iparm, 0, d, d, err)
      pd_have = .false.
    endif
  end subroutine pd_release

  ! Solve A x = b with PARDISO, for the row-wise sparse storage used by ILUCG:
  ! row i holds nt(i) entries, column nc(i,j), value a(i,j) (columns ascending).
  ! On success b is replaced by x and info = 0. Otherwise b is untouched and
  ! info /= 0, so the caller can run the legacy solver.
  subroutine pardiso_solve(a, b, mb, nc, nt, n, info)
    integer, intent(in) :: mb, n
    integer, intent(in) :: nc(n,mb), nt(n)
    real(8), intent(in) :: a(n,mb)
    real(8), intent(inout) :: b(n)
    integer, intent(out) :: info
    integer :: i, j, k, nnz, phase, err, perm(1)
    integer, allocatable :: ia(:), ja(:)
    real(8), allocatable :: av(:), x(:)
    logical :: same_pat
    external pardiso

    info = 1
    if (n < 1) return
    nnz = sum(nt)
    allocate(ia(n+1), ja(nnz), av(nnz), x(n))
    ia(1) = 1
    k = 0
    do i = 1, n
      ia(i+1) = ia(i) + nt(i)
      do j = 1, nt(i)
        k = k + 1
        ja(k) = nc(i,j)
        av(k) = a(i,j)
      enddo
    enddo

    same_pat = pd_have
    if (same_pat) same_pat = (size(pd_ia) == n+1 .and. size(pd_ja) == nnz)
    if (same_pat) same_pat = all(pd_ia == ia) .and. all(pd_ja == ja)

    if (same_pat) then
      if (all(pd_a == av)) then
        phase = 33          ! same matrix: reuse the factorisation
      else
        phase = 23          ! same pattern: numeric factorisation + solve
      endif
    else
      call pd_release()
      pd_pt = 0
      pd_iparm = 0          ! iparm(1)=0: MKL defaults
      phase = 13            ! analysis + factorisation + solve
    endif

    perm = 0
    x = 0d0
    call pardiso(pd_pt, 1, 1, 11, phase, n, av, ia, ja, perm, 1, pd_iparm, 0, b, x, err)
    if (err /= 0) then
      pd_have = .true.      ! free whatever PARDISO allocated
      call pd_release()
      return
    endif

    call move_alloc(ia, pd_ia)
    call move_alloc(ja, pd_ja)
    call move_alloc(av, pd_a)
    pd_have = .true.
    b = x
    info = 0
  end subroutine pardiso_solve

end module sle_solver
