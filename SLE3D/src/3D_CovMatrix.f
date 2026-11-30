
!******! calculate cross-covariance between storage and storage
	Subroutine CrossRff_3D(nnode,x,y,z,cx,cy,cz,var,model,
     & nmat,MatCenter,Rffr,isize,Rffr_dia,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nnode,model,nmat
	real*8 cx,cy,cz,var,covmod_3D,MatCenter(Nmat,4)
      integer*8 isize
	real*8 x(nnode),y(nnode),z(nnode),Rffr(isize)
      
	integer j,n
	real*8 xdl,ydl,zdl,xcen,ycen,zcen,covmod_tmp
      
      real*8 tstart,tend
      
      ! Rffr fft compression
      real*8 Rffr_dia(nmat)
      
      ! Rff
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
	call para_range_Rffr(nmat,isize,nprocs,myrank,istart,iend)
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rff.'
      !endif
      do j=istart,iend
      !do j=1,nmat
          xdl=MatCenter(j,2)
          ydl=MatCenter(j,3)
          zdl=MatCenter(j,4)
          do n=1,j
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              zcen=MatCenter(n,4)
    !          covmod_tmp=covmod(xcen,xdl,ycen,ydl,
    ! &        cx,cy,var,model)
              covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
     &        cx,cy,cz,var,model)
              Rffr(j*(j-1)/2+n)=covmod_tmp
              !Rffr(j*(j-1)/2+n)=0
          enddo
          !Rffr(j*(j-1)/2+j)=var
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
      call SendInfo_r8_Rffr2(nprocs,Rffr,nmat,isize)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    open(111,file='Rff.dat')
      !    do j=1,isize
      !        write(111,*) Rffr(j)
      !    enddo
      !    close(111)
      !endif
      
      ! Diagonal term
      do j=1,nmat
          Rffr_dia(j)=var
      enddo
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rff Done.',(tend-tstart),'secs'
      !endif
      
	return
      endsubroutine
      Subroutine CrossRff_3D2(nnode,x,y,z,cx,cy,cz,var,model,
     & nmat,MatCenter,Rffr,isize,Rffr_dia,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nnode,model,nmat
	real*8 cx,cy,cz,var,covmod_3D,MatCenter(Nmat,4)
      integer*8 isize,kk,kk2
	real*8 x(nnode),y(nnode),z(nnode),Rffr(isize)
      
	integer i,j,k,m,n
	real*8 xdl,ydl,zdl,xcen,ycen,zcen,covmod_tmp
      
      real*8 tstart,tend
      
      ! Rffr fft compression
      real*8 Rffr_dia(nmat)
      
      ! Rff
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
	call para_range_Rffr(nmat,isize,nprocs,myrank,istart,iend)
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rff.'
      !endif
      do j=istart,iend
      !do j=1,nmat
          xdl=MatCenter(j,2)
          ydl=MatCenter(j,3)
          zdl=MatCenter(j,4)
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(j-1,3) ! remainder 
          k=(j-1-m)/3
          do i=1,2
              kk=kk+j*k
          enddo
          kk=kk+j*(k+m)
          kk=kk/2
          
          do n=1,j
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              zcen=MatCenter(n,4)
    !          covmod_tmp=covmod(xcen,xdl,ycen,ydl,
    ! &        cx,cy,var,model)
              covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
     &        cx,cy,cz,var,model)
              
              ! Avoid multipling error when the integer is too huge.
              kk2=kk+n
              
              Rffr(kk2)=covmod_tmp
              !Rffr(j*(j-1)/2+n)=covmod_tmp
              !Rffr(j*(j-1)/2+n)=0
          enddo
          !Rffr(j*(j-1)/2+j)=var
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
      call SendInfo_r8_Rffr2(nprocs,Rffr,nmat,isize)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    open(111,file='Rff.dat')
      !    do j=1,isize
      !        write(111,*) Rffr(j)
      !    enddo
      !    close(111)
      !endif
      
      ! Diagonal term
      do j=1,nmat
          Rffr_dia(j)=var
      enddo
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rff Done.',(tend-tstart),'secs'
      !endif
      
	return
      endsubroutine
      
      real*8 function covmod_3D(x,x0,y,y0,z,z0,cx,cy,cz,var,model)
      integer model
      real*8 x,x0,y,y0,z,z0,cx,cy,cz,var
      real*8 arg
      
      ! Covariance types
      if(model .eq. 6) then    ! Exponential variogram model
         !arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2)
         !covmod=var*exp(-arg)
         arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2+((z-z0)/cz)**2)
         covmod_3D=var*exp(-arg)
      elseif(model .eq. 7) then    ! Exponential variogram model
         arg=abs((x-x0)/cx)+abs((y-y0)/cy)+abs((z-z0)/cz)
         covmod_3D=var*exp(-arg)
      elseif(model .eq. 5) then    ! Hole variogram model
         !arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2)
         !covmod=var*(1-arg)*exp(-arg)
      else
         write(*,*) "covariance model not implemented"
         return
      endif   
      return
      end
      