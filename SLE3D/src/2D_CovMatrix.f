!************************************************************
!************************************************************
! Rubin
!******! calculate cross-covariance between storage and storage
	Subroutine CrossRff(nnode,x,y,cx,cy,var,model,
     & nmat,MatCenter,Rffr,isize,Rffr_dia,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nnode,model,nmat
	real*8 cx,cy,cz,var,covmod,MatCenter(Nmat,4)
      integer*8 isize
	real*8 x(nnode),y(nnode),Rffr(isize)
      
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
          do n=1,j
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &        cx,cy,var,model)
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
      endsubroutine CrossRff
      
      real*8 function covmod(x,x0,y,y0,cx,cy,var,model)
      integer model
      real*8 x,x0,y,y0,cx,cy,var
      real*8 arg
      
      ! Covariance types
      if(model .eq. 6) then    ! Exponential variogram model
         arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2)
         covmod=var*exp(-arg)
      elseif(model .eq. 5) then    ! Hole variogram model
         arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2)
         covmod=var*(1-arg)*exp(-arg)
      else
         write(*,*) "covariance model not implemented"
         return
      endif   
      return
      end
********************************************************************************
********************************************************************************
      real*8 function covmod3d(x,x0,y,y0,cx,cy,var,model,z,z0,cz)
      integer model
      real*8 x,x0,y,y0,cx,cy,var
      real*8 arg
      real*8 z,z0,cz
      
      ! Covariance types
      if(model .eq. 6) then    ! Exponential variogram model
         arg=sqrt(((x-x0)/cx)**2+((y-y0)/cy)**2+((z-z0)/cz)**2)
         covmod3d=var*exp(-arg)
      else
         write(*,*) "covariance model not implemented"
         return
      endif   
      return
      end