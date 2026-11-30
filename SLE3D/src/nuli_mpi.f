!*********************************************************************
      ! MPI files
!*********************************************************************    
!	This subroutine generates the range for each process
      ! For rectangular matrix
	Subroutine para_range(n1,n2,nprocs,irank,ista,iend)
	implicit none
	include "mpif.h"
      
	integer  n1, n2, nprocs, irank, ista, iend
	integer iwork1, iwork2, iwork3
      integer ierr
      
      
      ! Yu-Li added 2016.11.09 start
      ! This new code enhences the parallel efficiency.
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      iwork2 = mod(n2-n1+1,nprocs)
      iwork3 = (n2-iwork2-n1+1)/nprocs
      
      ista = irank*iwork3+n1
      iend = (irank+1)*iwork3
      if(irank<iwork2) then
          ista=ista+irank
          iend=iend+irank+n1
      else
          ista=ista+iwork2
          iend=iend+iwork2+n1-1
      endif
      
	return
      ! Yu-Li added 2016.11.09 end
      
      !! Copied from RS/6000 SP: Practical MPI Program(Y. Aoyama, J. Nakano) page55
      !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
	!iwork1 = (n2-n1+1)/nprocs
	!iwork2 = mod(n2-n1+1,nprocs)
	!ista= irank*iwork1+n1+Min(irank,iwork2)
	!iend = ista+iwork1-1
	!if (iwork2>irank) iend=iend+1
	!return
      
      endSubroutine para_range
      
!	This subroutine generates the range for each process
      ! For triangular matrix
      ! Yu-Li added 2018.07.19
	Subroutine para_range_Rffr(nelem,isize,nprocs,irank,ista,iend)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,irank,ierr
      integer ista,iend
      
      integer nelem
	integer*8 isize
	real*8 tmp,tmp2
      
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      ! To avoid multipling error when the integer is too huge.
      !ista = sqrt(2*(irank-1)*isize/nprocs)-0.5 ! or round? use >0.5 to 1, <0.5 to 0
      !iend = sqrt(2*irank*isize/nprocs)-0.5

      tmp=isize**0.5
      !tmp=tmp*(2/nprocs)**0.5
      tmp=tmp*(2/real(nprocs))**0.5
      
      if(irank==0) then
          ista=1
      else
          tmp2=irank**0.5*tmp-0.5
          ista = nint(tmp2)+1
      endif
      
      if(irank+1==nprocs) then
          iend=nelem
      else
          tmp2=(irank+1)**0.5*tmp-0.5
          iend = nint(tmp2)
      endif
      
	return
      endSubroutine para_range_Rffr
!*********************************************************************
      ! This subroutine sends results between processors
      ! Parallel at nhwdata in single stress.
      ! Each well should have identical amount of obs time.
      ! Start from the first column.
	Subroutine SendInfo_r8_pms(nprocs,MyData,nelem,
     * maxnhwdata,nhwdata)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nhwdata,nelem,maxnhwdata
	real*8 MyData(nelem,maxnhwdata)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nhwdata,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=nelem*(jend-jstart+1)
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(1,jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_pms
      
      ! This subroutine sends results between processors
      ! Parallel at nhwdata in single stress.
      ! Each well should have identical amount of obs time.
      ! Start from the ndb column.
	Subroutine SendInfo_r8_pms2(nprocs,MyData,nelem,
     * maxnhwdata,ndb,nhwdata)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nhwdata,nelem,maxnhwdata,ndb
	real*8 MyData(nelem,maxnhwdata)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(ndb,nhwdata,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=nelem*(jend-jstart+1)
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(1,jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_pms2
      
      ! This subroutine sends results between processors
      ! Parallel at nhwdata in single stress.
      ! Each well should have identical amount of obs time.
	Subroutine SendInfo_i4_pms(nprocs,MyData,nelem,
     * maxnhwdata,nhwdata)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nhwdata,nelem,maxnhwdata
	integer MyData(nelem,maxnhwdata)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nhwdata,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=nelem*(jend-jstart+1)
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(1,jjsta(irank)),jjlen(irank),
     +         MPI_INTEGER,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_i4_pms
      
      ! This subroutine sends results between processors
      ! Parallel at nobwell in single stress.
      ! Each well may have different amount of obs time.
	Subroutine SendInfo_r8_Jfh(nprocs,MyData,nelem,maxnhwdata,
     & nobwell,notime)
	implicit none
	include "mpif.h"

	integer nprocs
	integer nelem,maxnhwdata,notime(nobwell),nobwell
	real*8 MyData(nelem,maxnhwdata)
      
      integer i
      
	integer jstart,jend,ierr,irank
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
       
          
      do irank = 0,nprocs-1
          call para_range(1,nobwell,nprocs,irank,jstart,jend)
         
          jjsta(irank)=1
          jjlen(irank)=0
          do i=1,jstart-1
              jjsta(irank)=jjsta(irank)+notime(i)
          enddo
          do i=jstart,jend
              jjlen(irank)=jjlen(irank)+notime(i)
          enddo
          jjlen(irank)=jjlen(irank)*nelem
      enddo

      do irank=0,nprocs-1
	  if (jjlen(irank) >0 ) then
	  call MPI_BCAST(Mydata(1,jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr)

	  endif
      enddo

	return
      endsubroutine SendInfo_r8_Jfh
      
	Subroutine SendInfo_r8_Jfh2(nprocs,MyData,nelem,maxnhwdata,
     & nobwell,notime,nob,maxnhwdaet)
	implicit none
	include "mpif.h"

	integer nprocs
	integer nelem,maxnhwdata,notime(nobwell),nobwell,nob(maxnhwdaet,1499),
     & maxnhwdaet
	real*8 MyData(nelem,maxnhwdata)
      
      integer i,kk,ne
      
	integer jstart,jend,ierr,irank
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
       
          
      do irank = 0,nprocs-1
          call para_range(1,nobwell,nprocs,irank,jstart,jend)
          do i=jstart,jend
              do kk=1,notime(i)
                  ne=nob(i,kk)
                  call MPI_BCAST(Mydata(1,ne),nelem,
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr)
              enddo
          enddo
      enddo

	return
      endsubroutine
      
      ! This subroutine sends results between processors
      ! Parallel at stress.
      ! Each stress may have different amount of obs well/time.
	Subroutine SendInfo_r8_hdatait(nprocs,MyData,maxnhwdata,
     & nctimes,nhwdaet)
	implicit none
	include "mpif.h"

	integer nprocs
	integer maxnhwdata,nhwdaet(nctimes),nctimes
	real*8 MyData(maxnhwdata)
      
      integer i
      
	integer jstart,jend,ierr,irank
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
       
          
      do irank = 0,nprocs-1
          call para_range(1,nctimes,nprocs,irank,jstart,jend)
         
          jjsta(irank)=1
          jjlen(irank)=0
          do i=1,jstart-1
              jjsta(irank)=jjsta(irank)+nhwdaet(i)
          enddo
          do i=jstart,jend
              jjlen(irank)=jjlen(irank)+nhwdaet(i)
          enddo
          jjlen(irank)=jjlen(irank)
      enddo

      do irank=0,nprocs-1
	  if (jjlen(irank) >0 ) then
	  call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr)

	  endif
      enddo

	return
      endsubroutine SendInfo_r8_hdatait
      
      ! This subroutine sends results between processors
      ! Parallel at nelem.
	Subroutine SendInfo_i4_estf(nprocs,MyData,nelem)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nelem
	integer MyData(nelem)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nelem,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=jend-jstart+1
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_INTEGER,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_i4_estf
      
      ! This subroutine sends results between processors
      ! Parallel at nelem.
	Subroutine SendInfo_r8_estf(nprocs,MyData,nelem)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nelem
	real*8 MyData(nelem)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nelem,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=jend-jstart+1
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_estf
      
      !This subroutine sends real type results between processors
	Subroutine SendInfo_r8_Rffr(nprocs,MyData,nelem,isize)
	implicit none
	include "mpif.h"

	integer nprocs
	integer jstart,jend,ierr,irank
	real*8 MyData(isize)
      integer nelem
	integer*8 isize
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      
      
      do irank = 0,nprocs-1
	   call para_range(1,nelem,nprocs,irank,jstart,jend)
	   jjsta(irank)=(jstart-1)*(jstart-2)/2+(jstart-1)+1
	   jjlen(irank)=(jstart+jend)*(jend-jstart+1)/2
      enddo

      do irank=0,nprocs-1
	  if(jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_Rffr
	Subroutine SendInfo_r8_Rffr2(nprocs,MyData,nelem,isize)
	implicit none
	include "mpif.h"

	integer nprocs
	integer jstart,jend,ierr,irank
	real*8 MyData(isize)
      integer nelem
	integer*8 isize
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      
      
      do irank = 0,nprocs-1
         call para_range_Rffr(nelem,isize,nprocs,irank,jstart,jend)
	   jjsta(irank)=(jstart-1)*(jstart-2)/2+(jstart-1)+1
	   jjlen(irank)=(jstart+jend)*(jend-jstart+1)/2
      enddo

      do irank=0,nprocs-1
	  if(jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo
      
	return
      endSubroutine SendInfo_r8_Rffr2
	Subroutine SendInfo_r8_Rffr_dia(nprocs,MyData,nelem,isize)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nelem
	real*8 MyData(nelem)
      integer*8 isize
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
          call para_range_Rffr(nelem,isize,nprocs,irank,jstart,jend)
	    jjsta(irank)=jstart
	    jjlen(irank)=jend-jstart+1
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_Rffr_dia
      
      !This subroutine sends real type results between processors
      ! Parallel on nelem
	Subroutine SendInfo_r8_Rffr_fft(nprocs,MyData,nelem,ncompfft)
	implicit none
	include "mpif.h"

	integer nprocs
	integer jstart,jend,ierr
      
	integer nelem,ncompfft
	real*8 MyData(ncompfft,3,nelem)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nelem,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=80*3*(jend-jstart+1)
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(1,1,jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_Rffr_fft
      
      ! This subroutine sends results between processors
      Subroutine SendInfo_r8_adj_f_AllObvwell(nprocs,MyData,
     & nnode,y,z,nObvWellAdj)
	implicit none
	include "mpif.h"

      integer nprocs
	integer jstart,jend,ierr
      
	integer nnode,y,z,nObvWellAdj
	real*8 MyData(nnode,y,z)
      
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
      integer irank
      
      do irank=0,nprocs-1
	  call  para_range(1,nObvWellAdj,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=nnode*y*(jend-jstart+1)
      enddo
      
      do irank=0,nprocs-1
	  if (jjlen(irank)>0) then
	    call MPI_BCAST(Mydata(1,1,jjsta(irank)),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr) 
	  endif
      enddo

	return
      endSubroutine SendInfo_r8_adj_f_AllObvwell
      ! This subroutine sends results between processors
      ! Parallel at nobwell in single stress.
      ! Each well may have different amount of obs time.
	Subroutine SendInfo_r8_LU(nprocs,MyData,nelem,col,rowb,rowe)
	implicit none
	include "mpif.h"

	integer nprocs
	integer nelem,col,rowb,rowe
	real*8 MyData(nelem,nelem)
      
      integer i
      
	integer jstart,jend,ierr,irank
	integer jjsta(0:nprocs-1),jjlen(0:nprocs-1)
       
      
      do irank=0,nprocs-1
	  call  para_range(rowb,rowe,nprocs,irank,jstart,jend)
	  jjsta(irank)=jstart
	  jjlen(irank)=jend-jstart+1
      enddo

      do irank=0,nprocs-1
	  if (jjlen(irank) >0 ) then
	  call MPI_BCAST(Mydata(jjsta(irank),col),jjlen(irank),
     +         MPI_DOUBLE_PRECISION,irank,MPI_COMM_WORLD,ierr)

	  endif
      enddo

	return
      endsubroutine SendInfo_r8_LU