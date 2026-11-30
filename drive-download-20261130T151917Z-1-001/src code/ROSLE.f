      subroutine cokrig2_ROSLE(x,y,nodmat,nelem,
     c nnode,nsolver,hdata,hdatait,iout,porw,werr,maxnhwdata,
     c printmessage,nmat,
     & MethodFlag,L,a,c,
     & hflag,Rhhr,Rhhr_dia,esth,
     & nkl,
     & fflag,gf,lamdaf,Hfh,Rffr_dia,Estf,
     % nfdata,lfdata,fdata,
     & sflag,gs,lamdas,Hsh,Rssr_dia,ests,
     % nsdata,lsdata,sdata,
     & aflag,ga,lamdaa,Hah,Raar_dia,Esta,
     % nadata,ladata,adata,
     & nflag,gn,lamdan,Hnh,Rnnr_dia,estn,
     % nndata,lndata,vndata,
     & tsflag,gts,lamdats,Htsh,Rtstsr_dia,Estts,
     % ntsdata,ltsdata,tsdata,
     & trflag,gtr,lamdatr,Htrh,Rtrtrr_dia,esttr,
     % ntrdata,ltrdata,trdata,
     & pflag,gp,lamdap,Hph,Rppr_dia,Estp,
     % npdata,lpdata,pdata,nnode_pump,ntpump,
     & nprocs,myrank)
     
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nsolver,
     & nelem,nnode,Nodmat(Nelem,9),iout
      parameter(maxnd=20000)
      character*2 porw(maxnhwdata)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      real*8 x(nnode),y(nnode)
      
      real*8 werr,bigdif,tmp,bigdif_zone(5),tmp_zone(5)
      
	integer nmat,MatGridNum
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	real*8 Estf(nmat),ests(nmat),
     & Esta(nmat),estn(nmat),
     & Estts(nmat),esttr(nmat)
      
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      integer i,j,k,kk,kkk,n
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      ! Could store L and U in A if use cholesky
      real*8 L(maxnhwdata,maxnhwdata),a(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata)
      
      ! Hard data
      integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
      real*8 fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),
     & vndata(maxnd,2),tsdata(maxnd,2),trdata(maxnd,2)
      integer lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd)
      
      !real*8 weights(maxnhwdata,nmat)
      !real*8 weights2(maxnhwdata,nnode_pump*ntpump)
      !real*8 weights3(maxnhwdata,nnode_BCH*ntBCH)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 Rhhr(maxnhwdata,maxnhwdata),Rhhr_dia(maxnhwdata),
     & esth(maxnhwdata)
      
      ! ROSLE
      integer nkl
	real*8 gf(nmat,nkl),lamdaf(nkl),Hfh(maxnhwdata,nkl)
	real*8 gs(nmat,nkl),lamdas(nkl),Hsh(maxnhwdata,nkl)
	real*8 ga(nmat,nkl),lamdaa(nkl),Hah(maxnhwdata,nkl)
	real*8 gn(nmat,nkl),lamdan(nkl),Hnh(maxnhwdata,nkl)
	real*8 gts(nmat,nkl),lamdats(nkl),Htsh(maxnhwdata,nkl)
	real*8 gtr(nmat,nkl),lamdatr(nkl),Htrh(maxnhwdata,nkl)
      
      integer pflag,nnode_pump,ntpump
      real*8 estp(nnode_pump*ntpump),Rppr_dia(nnode_pump*ntpump)
      integer npdata,lpdata(maxnd)
      real*8 pdata(maxnd,2)
	real*8 gp(nnode_pump*ntpump,nkl),lamdap(nkl),Hph(maxnhwdata,nkl)
      
        
      !Start SimSLE
      !-----------------------------------zonation method-----------------------------!rubin
* COKRIG f *********************************************************
        if(fflag==1)then
          ! Rfh
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,estf,gf,lamdaf,Hfh,Rffr_dia,fdata,nfdata)
        endif ! End of if(fflag==1)
* COKRIG s *********************************************************
        if (sflag==1) then
          ! Rsh
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,ests,gs,lamdas,Hsh,Rssr_dia,sdata,nsdata)
        endif
* COKRIG a *********************************************************
        if (aflag==1) then
          ! Rsh
    !      call SuccCokrig(Rhh,Rah,nodmat,nmat,
    ! c 		  nnode,hdata,hdatait,isize,Raar_dia,Raar,Esta,
    ! c                maxnhwdata,adata,nadata,L,
    ! c                printmessage,nprocs,myrank,MethodFlag,c,d,weights)
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,esta,ga,lamdaa,Hah,Raar_dia,adata,nadata)
        endif
* COKRIG n *********************************************************
        if (nflag==1) then
          ! Rsh
    !      call SuccCokrig(Rhh,Rnh,nodmat,nmat,
    ! c 		  nnode,hdata,hdatait,isize,Rnnr_dia,Rnnr,estn,
    ! c                maxnhwdata,vndata,nndata,L,
    ! c                printmessage,nprocs,myrank,MethodFlag,c,d,weights)
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,estn,gn,lamdan,Hnh,Rnnr_dia,vndata,nndata)
        endif
* COKRIG ts *********************************************************
        if (tsflag==1) then
          ! Rsh
    !      call SuccCokrig(Rhh,Rtsh,nodmat,nmat,
    ! c 		  nnode,hdata,hdatait,isize,Rtstsr_dia,Rtstsr,Estts,
    ! c                maxnhwdata,tsdata,ntsdata,L,
    ! c                printmessage,nprocs,myrank,MethodFlag,c,d,weights)
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,estts,gts,lamdats,Htsh,Rtstsr_dia,tsdata,ntsdata)
        endif
* COKRIG tr *********************************************************
        if (trflag==1) then
          ! Rsh
    !      call SuccCokrig(Rhh,Rtrh,nodmat,nmat,
    ! c 		  nnode,hdata,hdatait,isize,Rtrtrr_dia,Rtrtrr,esttr,
    ! c                maxnhwdata,trdata,ntrdata,L,
    ! c                printmessage,nprocs,myrank,MethodFlag,c,d,weights)
	    call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,esttr,gtr,lamdatr,Htrh,Rtrtrr_dia,trdata,ntrdata)
        endif
* COKRIG p *********************************************************
        if(pflag==1)then
          ! Rfh
	    call SuccCokrig_ROSLE_update_est2(nnode_pump*ntpump,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,estp,gp,lamdap,Hph,Rppr_dia,pdata,npdata)
        endif ! End of if(fflag==1)
      

      return
      endsubroutine
**************************************************************************
**************************************************************************
!*****successive cokriging estimation
	subroutine SuccCokrig_ROSLE_update_est(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,ests,g,lamda,H,Rssr_dia,sdata,nsdata)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd
	parameter(maxnd=20000)
	integer nmat,nnode,maxnhwdata,nsdata
	real*8 ests(nmat),sdata(maxnd,2),
     & hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & est,dif(maxnhwdata)
	real*8 Rssr_dia(nmat)
	real*8 b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata),a(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata)
      
      integer nkl
      real*8 g(nmat,nkl),lamda(nkl),H(maxnhwdata,nkl)
      
      real*8 H2(nkl,maxnhwdata),lamda_tmp(nkl)
      real*8,allocatable:: g2(:,:)
      
      ! CPU time
	real*8 time_start,time_end
      
      
!**********************************************************************************************
      ! Update est
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      !call cpu_time(time_start)
      ! Grab g out to reduce the cache miss.
      if(allocated(g2)) deallocate (g2)
      allocate(g2(nkl,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,nkl
              g2(j,nn)=g(n,j)
          enddo
      enddo
      !! Reduce cache miss
      H2(:,:)=transpose(H(:,:))
      do j=1,nkl
          lamda_tmp(j)=lamda(j)**0.5
      enddo
      do i=1,maxnhwdata
          do j=1,nkl
              H2(j,i)=H2(j,i)*lamda_tmp(j)
          enddo
      enddo 
      do i=1,maxnhwdata
          dif(i)=hdata(i,2)-hdatait(i)
      enddo 
      !call cpu_time(time_end)
      !write(*,*) (time_end-time_start),'sec'
      !call cpu_time(time_start)
      do n=istart,iend
      !do n=1,nmat
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=0
              do j=1,nkl                                !!! KLE
                  !b(i)=b(i)+H(i,j)*g(n,j)*lamda(j)**0.5 !!! KLE ! Need to modify to reduce the catch hit. But will increase the storage (nmat*maxnhwdata)
                  b(i)=b(i)+H2(j,i)*g2(j,nn)
              enddo                                     !!! KLE
          enddo 
          if(MethodFlag==2) then
              ! Using LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(maxnhwdata,L,a,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(a,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts) !cache miss issue need to be solved when number of obs is huge.
          endif
          
          est=0.
          do i=1,maxnhwdata
              !dif=hdata(i,2)-hdatait(i)
              ! Update estimated hydraulic properties.
              ! f^(i) = f^(i-1) + mu(h-h*)
              est=est+wts(i)*dif(i) ! update K
          enddo  
          ests(n)=ests(n)+est
      enddo ! End of n=1,nmat
      
      if(allocated(g2)) deallocate (g2)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,ests,nmat)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      
*------- Hard data
       ! log scale
       !do n=1,nsdata
       !   ests(nint(sdata(n,1)))=sdata(n,2)
       !enddo
       ! normal scale
       do n=1,nsdata
          ests(nint(sdata(n,1)))=0
       enddo
      
      
	return
	endsubroutine
	subroutine SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c hdata,hdatait,maxnhwdata,
     & nprocs,myrank,
     & MethodFlag,a,L,c,
     & nkl,ests,g,lamda,H,Rssr_dia,sdata,nsdata)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd
	parameter(maxnd=20000)
	integer nmat,nnode,maxnhwdata,nsdata
	real*8 ests(nmat),sdata(maxnd,2),
     & hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & est,dif(maxnhwdata)
	real*8 Rssr_dia(nmat)
	real*8 b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata),a(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata)
      
      integer nkl
      real*8 g(nmat,nkl),lamda(nkl),H(maxnhwdata,nkl)
      
      real*8 H2(nkl,maxnhwdata),lamda_tmp(nkl)
      real*8,allocatable:: g2(:,:)
      
      ! CPU time
	real*8 time_start,time_end
      
      
!**********************************************************************************************
      ! Update est
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      !call cpu_time(time_start)
      ! Grab g out to reduce the cache miss.
      if(allocated(g2)) deallocate (g2)
      allocate(g2(nkl,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,nkl
              g2(j,nn)=g(n,j)
          enddo
      enddo
      !! Reduce cache miss
      H2(:,:)=transpose(H(:,:))
      do j=1,nkl
          lamda_tmp(j)=lamda(j)**0.5
      enddo
      do i=1,maxnhwdata
          do j=1,nkl
              H2(j,i)=H2(j,i)*lamda_tmp(j)
          enddo
      enddo 
      do i=1,maxnhwdata
          dif(i)=hdata(i,2)-hdatait(i)
      enddo 
      if(MethodFlag==2) then
          ! Using LU decomposition
          ! Ld=dif
          ! U*wts=d
          call LUdecomp2(maxnhwdata,L,a,dif,wts)
      elseif(MethodFlag==3) then
          ! Using QR decomposition
          ! Q'*dif=d
          ! R*wts=d
          call qrsolv(a,maxnhwdata,c,dif)
          call LUdecomp3(maxnhwdata,L,dif,wts) !cache miss issue need to be solved when number of obs is huge.
      endif
      !call cpu_time(time_end)
      !write(*,*) (time_end-time_start),'sec'
      !call cpu_time(time_start)
      do n=istart,iend
      !do n=1,nmat
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=0
              do j=1,nkl                                !!! KLE
                  !b(i)=b(i)+H(i,j)*g(n,j)*lamda(j)**0.5 !!! KLE ! Need to modify to reduce the catch hit. But will increase the storage (nmat*maxnhwdata)
                  b(i)=b(i)+H2(j,i)*g2(j,nn)
              enddo                                     !!! KLE
          enddo 
          
          est=0.
          do i=1,maxnhwdata
              !dif=hdata(i,2)-hdatait(i)
              ! Update estimated hydraulic properties.
              ! f^(i) = f^(i-1) + mu(h-h*)
              est=est+wts(i)*b(i) ! update K
          enddo  
          ests(n)=ests(n)+est
      enddo ! End of n=1,nmat
      
      if(allocated(g2)) deallocate (g2)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,ests,nmat)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      
*------- Hard data
       ! log scale
       !do n=1,nsdata
       !   ests(nint(sdata(n,1)))=sdata(n,2)
       !enddo
       ! normal scale
       do n=1,nsdata
          ests(nint(sdata(n,1)))=0
       enddo
      
      
	return
	endsubroutine
	subroutine SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,g,lamda,H,Rffr_dia)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nmat,maxnhwdata
	real*8 Rffr_dia(nmat)
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      integer nkl
      real*8 g(nmat,nkl),lamda(nkl),H(maxnhwdata,nkl)
      real*8 v(maxnhwdata,nkl)
      real*8 tmp(nkl,nkl),u(nkl,nkl),g_new(nmat,nkl)
      
      integer count
      real*8 tmp3,tmp4(nkl)
      
      
!**********************************************************************************************
      ! Update g and lamda
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nkl
          ! Solve krig weighting
          do i=1,maxnhwdata
              b(i)=H(i,n)                                   !!! KLE
          enddo 
          if(MethodFlag==2) then
              ! Using LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(maxnhwdata,L,a,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(a,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts)
          endif
          ! Store wts into a matrix to reduce the catche hit when calculating Rffr
          v(:,n)=wts(:)
      enddo ! End of n=1,nkl
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,v,maxnhwdata,nkl,nkl)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      
      ! H'v
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nkl
          do j=1,nkl
              tmp(j,n)=0
              do i=1,maxnhwdata
                  tmp(j,n)=tmp(j,n)+v(i,n)*H(i,j) ! tmp=(1:nkl,1:nkl)
              enddo
          enddo
      enddo
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,tmp,nkl,nkl,nkl)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !open(31,file='vh.dat')
      !do i=1,nkl
      !    write(31,'(<nkl>(1xf15.8))') (tmp(i,j),j=1,nkl)
      !enddo
      !close(31)
      
      ! I-H'v
      do n=1,nkl
          tmp(n,n)=tmp(n,n)-1
      enddo
      tmp(:,:)=-tmp(:,:)
      !open(31,file='Ivh.dat')
      !do i=1,nkl
      !    write(31,'(<nkl>(1xf15.8))') (tmp(i,j),j=1,nkl)
      !enddo
      !close(31)
      
      ! lamda^0.5*(I-H'v)'*lamda'^0.5
      do n=1,nkl
          do i=1,nkl
              u(i,n)=sqrt(lamda(i))*tmp(n,i)
          enddo
      enddo
      do n=1,nkl
          do i=1,nkl
              tmp(i,n)=u(i,n)*sqrt(lamda(n))
          enddo
      enddo
      !open(31,file='new_eigen.dat')
      !do i=1,nkl
      !    write(31,'(<nkl>(1xf15.8))') (tmp(i,j),j=1,nkl)
      !enddo
      !close(31)
          
      ! Eigenvalue decomposition
      call dsvdcmp(tmp,nkl,nkl,nkl,nkl,lamda,u)
      ! Sort eigenvalue and eigenvector from large to small.
      do j=1,10000
          count=0
          do i=1,nkl-1
              if(lamda(i)<lamda(i+1)) then
                  tmp3=lamda(i)
                  tmp4(:)=u(:,i)
                  lamda(i)=lamda(i+1)
                  u(:,i)=u(:,i+1)
                  lamda(i+1)=tmp3
                  u(:,i+1)=tmp4(:)
              
                  count=count+1
              endif
          enddo
          if(count==0) exit
      enddo
      
      !open(31,file='new_lamda.dat')
      !do i=1,nkl
      !    write(31,*) lamda(i)
      !enddo
      !close(31)
      !open(31,file='u.dat')
      !do i=1,nkl
      !    write(31,'(<nkl>(1xf15.8))') (u(i,j),j=1,nkl)
      !enddo
      !close(31)
      
      ! Update g
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nkl
          g_new(:,n)=0
          do j=1,nkl
              do i=1,nmat
                  g_new(i,n)=g_new(i,n)+g(i,j)*u(j,n)
              enddo
          enddo
      enddo
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,g_new,nmat,nkl,nkl)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      g(:,:)=g_new(:,:)
      !open(31,file='g_new.dat')
      !do i=1,nmat
      !    write(31,'(<nkl>(1xf15.8))') (g(i,j),j=1,nkl)
      !enddo
      !close(31)
      
      ! Calculate residual variance
      ! Which one is faster?? yu-li
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
      !do n=istart,iend
      !!do n=1,nmat
      !    Rffr_dia(n)=0
      !    do i=1,nkl
      !        Rffr_dia(n)=Rffr_dia(n)+g_new(n,i)**2*lamda(i)
      !    enddo
      !    if(Rffr_dia(n).lt.0.0) Rffr_dia(n)=0.0 ! Necessary? How about g and lamda if var<0?
      !enddo
      !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_estf(nprocs,nmat,Rffr_dia)
      !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      Rffr_dia(:)=0
      do i=1,nkl
          do n=1,nmat
              Rffr_dia(n)=Rffr_dia(n)+g_new(n,i)**2*lamda(i)
          enddo
      enddo
      do n=1,nmat
          if(Rffr_dia(n).lt.0.0) Rffr_dia(n)=0.0 ! Necessary? How about g and lamda if var<0?
      enddo
      
      
	return
      endsubroutine
      
      subroutine invRhh(Rhh,maxnhwdata,werr,porw,
     & hflag,Rhhr,
     & MethodFlag,L,a,c,
     * nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnhwdata
      
      real*8 werr,bigdif,tmp,bigdif_zone(5),tmp_zone(5)
      
      real*8 Rhh(maxnhwdata,maxnhwdata)
      
      integer i,j,k,kk,kkk,n
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      ! Could store L and U in A if use cholesky
      real*8 L(maxnhwdata,maxnhwdata),a(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 Rhhr(maxnhwdata,maxnhwdata)
      
      character*2 porw(maxnhwdata)
      
      
      !Add stabilizer on the diagonal term
      bigdif_zone(:)=0 ! Max. head variance (head uncertainty).
      do i=1,maxnhwdata
          if(porw(i)=='p') then
              if(Rhh(i,i).gt.bigdif_zone(1)) bigdif_zone(1)=Rhh(i,i)
          elseif(porw(i)=='q' .or. porw(i)=='q1' .or. porw(i)=='q2' .or.
     & porw(i)=='c') then
              if(Rhh(i,i).gt.bigdif_zone(2)) bigdif_zone(2)=Rhh(i,i) !~
          endif
      enddo
      tmp_zone(1)=werr*bigdif_zone(1)
      do j=2,5
          tmp_zone(j)=werr*1*bigdif_zone(j) !~
      enddo
      
      do i=1,maxnhwdata
          if(porw(i)=='p') then
              !Rhh(i,i)=Rhh(i,i)*(1+werr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(1) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+werr)+tmp_zone(1) ! levenberg marquardt algorithm
              !Rhh(i,i)=Rhh(i,i)*(1+0.1)
              !Rhh(i,i)=Rhh(i,i)+0.005**2
          elseif(porw(i)=='q' .or. porw(i)=='q1' .or. porw(i)=='q2' .or.
     & porw(i)=='c') then !~
              Rhh(i,i)=Rhh(i,i)*(1+werr*1)+tmp_zone(2)
          endif
      enddo
      
      ! Update h ! yu-li 2018.12.01
      if(hflag==1) Rhh(:,:)=Rhh(:,:)+Rhhr(:,:)
      
      ! Solve inv(Rhh)
      MethodFlag=2
      ! Using Cholesky LU decomposition
      if(maxnhwdata<1000) then
          call CholeskyL(Rhh,maxnhwdata,L,MethodFlag)
          if(MethodFlag==3) call QRdecomp2(Rhh,maxnhwdata,c,d,
     & MethodFlag)
      else
          call CholeskyL_para3(Rhh,maxnhwdata,L,
     & nprocs,myrank,MethodFlag)
          if(MethodFlag==3) call QRdecomp(Rhh,maxnhwdata,c,d,
     & MethodFlag,nprocs,myrank)
      endif
      if(MethodFlag==4) then
          ! Rhh is singular
          if(myrank==0) write(*,*) 'Rhh is singular. Stop'
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          stop
      endif 
      a(:,:)=Rhh(:,:)
      if(MethodFlag==3) then
          ! Constract R matrix
          L(:,:)=a(:,:)
          do i=1,maxnhwdata
              L(i,i)=d(i)
          enddo
      endif
      
      return
      endsubroutine
      
      subroutine SuccCokrig9(nkl,nmat,maxnhwdata,
     & MethodFlag,L,a,c,
     * nprocs,myrank,
     & fflag,gf,lamdaf,Hfh,Rffr_dia,
     & sflag,gs,lamdas,Hsh,Rssr_dia,
     & aflag,ga,lamdaa,Hah,Raar_dia,
     & nflag,gn,lamdan,Hnh,Rnnr_dia,
     & tsflag,gts,lamdats,Htsh,Rtstsr_dia,
     & trflag,gtr,lamdatr,Htrh,Rtrtrr_dia,
     & pflag,gp,lamdap,Hph,Rppr_dia,nnode_pump,ntpump)
      implicit none
      
      ! MPI
	include "mpif.h"
      integer nprocs,myrank
      integer istart,iend,ierr
      
      integer maxnhwdata,nmat
      
      ! LU Decomposition
      integer MethodFlag
      real*8 L(maxnhwdata,maxnhwdata) ! Could store half of matrix as Rffr !!! Yu-Li 2017.05.02
      
      ! QR Decomposition
      real*8 a(maxnhwdata,maxnhwdata),c(maxnhwdata)
      
      ! Temporary matrices
      !real*8 weights(maxnhwdata,nkl)
      
      integer nkl
      integer fflag
      real*8 gf(nmat,nkl),lamdaf(nkl),Hfh(maxnhwdata,nkl),
     & Rffr_dia(nmat)
      integer sflag
      real*8 gs(nmat,nkl),lamdas(nkl),Hsh(maxnhwdata,nkl),
     & Rssr_dia(nmat)
      integer aflag
      real*8 ga(nmat,nkl),lamdaa(nkl),Hah(maxnhwdata,nkl),
     & Raar_dia(nmat)
      integer nflag
      real*8 gn(nmat,nkl),lamdan(nkl),Hnh(maxnhwdata,nkl),
     & Rnnr_dia(nmat)
      integer tsflag
      real*8 gts(nmat,nkl),lamdats(nkl),Htsh(maxnhwdata,nkl),
     & Rtstsr_dia(nmat)
      integer trflag
      real*8 gtr(nmat,nkl),lamdatr(nkl),Htrh(maxnhwdata,nkl),
     & Rtrtrr_dia(nmat)
      integer pflag,nnode_pump,ntpump
      real*8 gp(nnode_pump,nkl),lamdap(nkl),Hph(maxnhwdata,nkl),
     & Rppr_dia(nnode_pump*ntpump)
      
      
      if(fflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gf,lamdaf,Hfh,Rffr_dia)
      if(sflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gs,lamdas,Hsh,Rssr_dia)
      if(aflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,ga,lamdaa,Hah,Raar_dia)
      if(nflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gn,lamdan,Hnh,Rnnr_dia)
      if(tsflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gts,lamdats,Htsh,Rtstsr_dia)
      if(trflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gtr,lamdatr,Htrh,Rtrtrr_dia)
      if(pflag==1)
     & call SuccCokrig_ROSLE_update_lamda_g(nnode_pump,
     c maxnhwdata,nprocs,myrank,
     & MethodFlag,L,a,c,
     & nkl,gp,lamdap,Hph,Rppr_dia)
      
      return
      endsubroutine
      
      subroutine SuccCokrig10(nkl,nmat,maxnhwdata,
     & MethodFlag,L,a,c,
     * nprocs,myrank,
     & isize,
     & fflag,Rfh,Rffr,Rffr_dia,
     & sflag,Rsh,Rssr,Rssr_dia,
     & aflag,Rah,Raar,Raar_dia,
     & nflag,Rnh,Rnnr,Rnnr_dia,
     & tsflag,Rtsh,Rtstsr,Rtstsr_dia,
     & trflag,Rtrh,Rtrtrr,Rtrtrr_dia)
      implicit none
      
      ! MPI
	include "mpif.h"
      integer nprocs,myrank
      integer istart,iend,ierr
      
      integer*8 isize
      integer maxnhwdata,nmat
      
      ! LU Decomposition
      integer MethodFlag
      real*8 L(maxnhwdata,maxnhwdata) ! Could store half of matrix as Rffr !!! Yu-Li 2017.05.02
      
      ! QR Decomposition
      real*8 a(maxnhwdata,maxnhwdata),c(maxnhwdata)
      
      ! Temporary matrices
      !real*8 weights(maxnhwdata,nkl)
      
      integer nkl
      integer fflag
	real*8 Rfh(nmat,maxnhwdata),Rffr(isize),Rffr_dia(nmat)
      integer sflag
	real*8 Rsh(nmat,maxnhwdata),Rssr(isize),Rssr_dia(nmat)
      integer aflag
	real*8 Rah(nmat,maxnhwdata),Raar(isize),Raar_dia(nmat)
      integer nflag
	real*8 Rnh(nmat,maxnhwdata),Rnnr(isize),Rnnr_dia(nmat)
      integer tsflag
	real*8 Rtsh(nmat,maxnhwdata),Rtstsr(isize),Rtstsr_dia(nmat)
      integer trflag
	real*8 Rtrh(nmat,maxnhwdata),Rtrtrr(isize),Rtrtrr_dia(nmat)
      
      
      if(fflag==1)
     & call SuccCokrig_update_Rffr2(Rfh,Rffr_dia,Rffr,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      if(sflag==1)
     & call SuccCokrig_update_Rffr2(Rsh,Rssr_dia,Rssr,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      if(aflag==1)
     & call SuccCokrig_update_Rffr2(Rah,Raar_dia,Raar,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      if(nflag==1)
     & call SuccCokrig_update_Rffr2(Rnh,Rnnr_dia,Rnnr,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      if(tsflag==1)
     & call SuccCokrig_update_Rffr2(Rtsh,Rtstsr_dia,Rtstsr,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      if(trflag==1)
     & call SuccCokrig_update_Rffr2(Rtrh,Rtrtrr_dia,Rtrtrr,
     c nmat,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
      
      return
      endsubroutine
      
      subroutine calculate_HH(Rhh,maxnhwdata,nkl,
     & fflag,sflag,aflag,nflag,pflag,tsflag,trflag,
     & Hfh,Hsh,Hah,Hnh,Hph,Htsh,Htrh,
     & nprocs,myrank)
      implicit none
      
      ! MPI
	include "mpif.h"
      integer nprocs,myrank
      integer istart,iend,ierr
      
      integer i,j,k,m,n
      integer maxnhwdata,nkl
      real*8 Rhh(maxnhwdata,maxnhwdata)
      
      integer fflag
      real*8 Hfh(maxnhwdata,nkl)
      integer sflag
      real*8 Hsh(maxnhwdata,nkl)
      integer aflag
      real*8 Hah(maxnhwdata,nkl)
      integer nflag
      real*8 Hnh(maxnhwdata,nkl)
      integer tsflag
      real*8 Htsh(maxnhwdata,nkl)
      integer trflag
      real*8 Htrh(maxnhwdata,nkl)
      integer pflag
      real*8 Hph(maxnhwdata,nkl)
      
      
	call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      do j=istart,iend
      !do j=1,maxnhwdata
          do i=1,maxnhwdata
              Rhh(i,j)=0
              if(fflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Hfh(i,k)*Hfh(j,k)
                  enddo
              endif
              if(sflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Hsh(i,k)*Hsh(j,k)
                  enddo
              endif
              if(aflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Hah(i,k)*Hah(j,k)
                  enddo
              endif
              if(nflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Hnh(i,k)*Hnh(j,k)
                  enddo
              endif
              if(tsflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Htsh(i,k)*Htsh(j,k)
                  enddo
              endif
              if(trflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Htrh(i,k)*Htrh(j,k)
                  enddo
              endif
              if(pflag==1) then
                  do k=1,nkl
                      Rhh(i,j)=Rhh(i,j)+Hph(i,k)*Hph(j,k)
                  enddo
              endif
          enddo
      enddo
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rhh,maxnhwdata,
     & maxnhwdata,maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine
      subroutine JtoH(nkl,maxnhwdata,nmat,
     & H,Jfh,g,lamda,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      
      integer nkl,maxnhwdata,nmat
      real*8 H(maxnhwdata,nkl),Jfh(nmat,maxnhwdata),
     & g(nmat,nkl),lamda(nkl)
      
      ! Reduce computation cost
      real*8 lamda2(nkl)
      
      
      !do i=1,nkl
      !    do j=1,maxnhwdata
      !        H(j,i)=0
      !        do k=1,nmat
      !            H(j,i)=H(j,i)+Jfh(k,j)*g(k,i)*lamda(i)**0.5
      !        enddo
      !    enddo
      !enddo
      
      do k=1,nkl
          lamda2(k)=lamda(k)**0.5
      enddo
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          do j=1,maxnhwdata
              H(j,i)=0
              do k=1,nmat
                  H(j,i)=H(j,i)+Jfh(k,j)*g(k,i)
              enddo
          enddo
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,H,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      do i=1,nkl
          do j=1,maxnhwdata
              H(j,i)=H(j,i)*lamda2(i)
          enddo
      enddo
      
      return
      endsubroutine
      subroutine JtoH2(nkl,maxnhwdata,nmat,nhwdata,ndb,
     & H,Jfh,g,lamda,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      
      integer nkl,maxnhwdata,nmat,nhwdata,ndb
      real*8 H(maxnhwdata,nkl),Jfh(nmat,nhwdata),
     & g(nmat,nkl),lamda(nkl)
      
      real*8 lamda_tmp(nkl)
      
      
          ! Save computation time
      !    do i=1,nkl
      !        do j=1,nhwdata
      !            !H(j+ndb-1,i)=0
      !            H(i,j+ndb-1)=0
      !            do k=1,nmat
      !!H(j+ndb-1,i)=H(j+ndb-1,i)+Jfh(k,j)*g(k,i)*lamda(i)**0.5
      !H(i,j+ndb-1)=H(i,j+ndb-1)+Jfh(k,j)*g(k,i)*lamda(i)**0.5
      !            enddo
      !        enddo
      !    enddo
          do i=1,nkl
              lamda_tmp(i)=lamda(i)**0.5
          enddo
          
          ! Can parallel. Speed up? Need to test.
          call para_range(1,nkl,nprocs,myrank,istart,iend)
          do i=istart,iend
          !do i=1,nkl
              do j=1,nhwdata
                  H(j+ndb-1,i)=0
                  do k=1,nmat
                      H(j+ndb-1,i)=H(j+ndb-1,i)+Jfh(k,j)*g(k,i)
                  enddo
              enddo
          enddo
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_pms(nprocs,H,maxnhwdata,nkl,nkl)
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr) 
          
          do i=1,nkl
              do j=1,nhwdata
                  H(j+ndb-1,i)=H(j+ndb-1,i)*lamda_tmp(i)
              enddo
          enddo
      
      return
      endsubroutine
      subroutine CovariancePrimary7(g,lamda,nkl,cx,cy,cz,var,
     & nnode,nmat,x,y,z,MatCenter2,ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer nkl,nnode,nmat
      real*8 var,cx,cy,cz,x(nnode),y(nnode),z(nnode),
     & lamda(nkl),g(nmat,nkl),MatCenter(nnode,3),
     & MatCenter2(nmat,4)
      
      integer i,j,k,m,n
      
      integer nx,ny,nz
      real*8,allocatable:: gx(:,:),gy(:,:),gz(:,:),
     & lamdax(:),lamday(:),lamdaz(:),
     & gx_base(:,:),gy_base(:,:),gz_base(:,:)
      real*8 avg,tmp,lamda_tmp(nmat),nxnynz(nmat,3)
      logical found
      CHARACTER*128 string
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! Must be a brick domain
      
      ! Assume exp variogram
      ! arg=sqrt(abs((x-x0)/cx)+abs((y-y0)/cy)+abs((z-z0)/cz))
      ! cov=var*exp(-arg)=var*exp(-arg(x))*exp(-arg(y))*exp(-arg(z))
      
      ! Define nx, ny, nz
      ! Find number of element in xyz directions
      MatCenter(:,:)=0
      nx=0
      ny=0
      nz=0
      do i=1,nmat
          ! x
          found=.true.
          do j=1,nx
              if(MatCenter2(i,2)==MatCenter(j,1)) then
                  found=.false.
                  exit
              endif
          enddo
          if(found) then
              nx=nx+1
              MatCenter(nx,1)=MatCenter2(i,2)
          endif
          
          ! y
          found=.true.
          do j=1,ny
              if(MatCenter2(i,3)==MatCenter(j,2)) then
                  found=.false.
                  exit
              endif
          enddo
          if(found) then
              ny=ny+1
              MatCenter(ny,2)=MatCenter2(i,3)
          endif
          
          ! z
          if(ModDims23==2) then
              nz=1
          else
            found=.true.
            do j=1,nz
              if(MatCenter2(i,4)==MatCenter(j,3)) then
                  found=.false.
                  exit
              endif
            enddo
            if(found) then
              nz=nz+1
              MatCenter(nz,3)=MatCenter2(i,4)
            endif
          endif
      enddo
      
      if(nx>800) nx=800
      if(ny>800) ny=800
      if(nz>800) nz=800
      
      ! Generate g and lamda by the analytical solution
      allocate(lamdax(nx))
      allocate(lamday(ny))
      allocate(lamdaz(nz))
      allocate(gx(nmat,nx))
      allocate(gy(nmat,ny))
      allocate(gz(nmat,nz))
      allocate(gx_base(nx,nx))
      allocate(gy_base(ny,ny))
      allocate(gz_base(nz,nz))
      call CovariancePrimary8(gx_base,lamdax,nx,cx,var,1,
     & MatCenter,nnode)
      call CovariancePrimary8(gy_base,lamday,ny,cy,var,2,
     & MatCenter,nnode)
      if(ModDims23==2) then
          lamdaz(:)=1
          gz_base(:,:)=1
      else
          call CovariancePrimary8(gz_base,lamdaz,nz,cz,var,3,
     & MatCenter,nnode)
      endif
      
      ! Form g and lamda
      do i=1,nz
          do j=1,ny
              do k=1,nx
                  m=nx*ny*(i-1)+nx*(j-1)+k
                  gx(m,:)=gx_base(k,:)
                  gy(m,:)=gy_base(j,:)
                  gz(m,:)=gz_base(i,:)
              enddo
          enddo
      enddo
      
      ! Check whether number of eigenvalue is enough
      lamda_tmp(:)=0
      nxnynz(:,:)=0  ! For construction of eigenvector
      do i=1,nx
          do j=1,ny
              do k=1,nz
                  ! 3-D
                  tmp=lamdax(i)*lamday(j)*lamdaz(k)
                  ! 2-D
                  !tmp=lamdax(i)*lamday(j)
                  !tmp=lamdax(i)*lamdaz(k)
                  !tmp=lamday(j)*lamdaz(k)
                  ! 1-D
                  !tmp=lamdax(i)
                  !tmp=lamday(j)
                  !tmp=lamdaz(k)
                  
                  ! Sort eigenvalue from large to small
                  do m=1,nmat
                      if(tmp>lamda_tmp(m)) then
                          ! Shift
                          do n=nmat,m+1,-1
                              lamda_tmp(n)=lamda_tmp(n-1)
                              nxnynz(n,1)=nxnynz(n-1,1) ! nx
                              nxnynz(n,2)=nxnynz(n-1,2) ! ny
                              nxnynz(n,3)=nxnynz(n-1,3) ! nz
                          enddo
                          
                          ! Add
                          lamda_tmp(m)=tmp
                          nxnynz(m,1)=i ! nx
                          nxnynz(m,2)=j ! ny
                          nxnynz(m,3)=k ! nz
                          exit
                      endif
                  enddo
              enddo
          enddo
      enddo
      
      ! Calculate variance explained
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
      avg=0
      do i=1,nmat
          avg=avg+lamda_tmp(i)
          if(i==nkl) tmp=avg
      enddo
      write(string,'(A,I7,A,F5.3,A)') 
     & 'nkl = ',nkl,' explains ',tmp/avg,' of variance.'
      write(*,*) string
      call printmessage_5(string)
      
          open(31,file='lamda.dat')
          do i=1,nmat
              write(31,*) lamda_tmp(i)
          enddo
          close(31)
      endif
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Calculate eigenvalue and eigenvector
      do m=1,nkl
          lamda(m)=lamda_tmp(m)
          
          i=nxnynz(m,1) ! nx
          j=nxnynz(m,2) ! ny
          k=nxnynz(m,3) ! nz
          do n=1,nmat
              ! 3-D
              g(n,m)=gx(n,i)*gy(n,j)*gz(n,k)
              ! 2-D
              !g(n,m)=gx(n,i)*gy(n,j)
              !g(n,m)=gx(n,i)*gz(n,k)
              !g(n,m)=gy(n,j)*gz(n,k)
              ! 1-D
              !g(n,m)=gx(n,i)
              !g(n,m)=gy(n,j)
              !g(n,m)=gz(n,k)
          enddo
      enddo
      !lamda(:)=lamda(:)/var**2 !!! Delete if analytical solution is use. Now use SVD to approximate g and lamda.
      lamda(:)=lamda(:)*var     ! Analytical solution
      
      !open(31,file='lamda.dat')
      !do i=1,nkl
      !    write(31,*) lamda(i)
      !enddo
      !close(31)
      deallocate(lamdax)
      deallocate(lamday)
      deallocate(lamdaz)
      deallocate(gx)
      deallocate(gy)
      deallocate(gz)
      deallocate(gx_base)
      deallocate(gy_base)
      deallocate(gz_base)
      return
      endsubroutine
      
      subroutine CovariancePrimary8(g,lamda,nmat,cx,var,xyz,
     & MatCenter,nnode)
      implicit none
      
      integer i,j,k,m,n
      
      integer xyz,nmat,nnode
      real*8 cx,var,MatCenter(nnode,3),g(nmat,nmat),Lamda(nmat)
      
      integer count
      real*8 xdl,xcen,covmod_3D,tmp2,tmp3
      real*8 rffr(nmat,nmat),tmp(nmat)
      
      real*8 Lx,x,w(nmat),wl,wr,v1,v2
      
      
      ! Analytical solution
      Lx=maxval(MatCenter(:,xyz)) ! Should be larger than this value. Fix it later.
      
      ! Characteristic equation. Find positive root
      wl=0
      wr=0.00001
      do j=1,nmat
          do while(.true.)
              v1=(cx**2*wl**2-1)*sin(wl*Lx)-2*cx*wl*cos(wl*Lx)
              v2=(cx**2*wr**2-1)*sin(wr*Lx)-2*cx*wr*cos(wr*Lx)
              if(v1*v2<0) then
                  w(j)=(wl+wr)/2
              endif
              wl=wr
              wr=wr+0.00001
              if(v1*v2<0) exit
          enddo
      enddo
      
      ! Eigenvalue and Eigenvector
      do j=1,nmat
          ! Eigenvalue
          lamda(j)=2*cx/(cx**2*w(j)**2+1)
          
          ! Eigenvector
          do n=1,nmat
              x=MatCenter(n,xyz)
              g(n,j)=(cx*w(j)*cos(w(j)*x)+sin(w(j)*x))/
     & ((cx**2*w(j)**2+1)*Lx/2+cx)**0.5
          enddo 
      enddo
      
      
      return
      
      
      tmp2=0
      tmp3=1
      do j=1,nmat
          xdl=MatCenter(j,xyz)
          do n=1,nmat
              xcen=MatCenter(n,xyz)
		    Rffr(n,j)=covmod_3D(xcen,xdl,tmp2,tmp2
     c               ,tmp2,tmp2,cx,tmp3,tmp3,var,7)
          enddo 
      enddo
      !open(31,file='Rffr.dat')
      !do i=1,nmat
      !    write(31,'(<nmat>(1xf15.8))') (Rffr(i,j),j=1,nmat)
      !enddo
      !close(31)
      
          ! Eigenvalue decomposition
      call dsvdcmp(Rffr,nmat,nmat,nmat,nmat,lamda,g)
      ! Sort eigenvalue and eigenvector from large to small.
      do j=1,100
      count=0
      do i=1,nmat-1
          if(lamda(i)<lamda(i+1)) then
              tmp2=lamda(i)
              tmp(:)=g(:,i)
              lamda(i)=lamda(i+1)
              g(:,i)=g(:,i+1)
              lamda(i+1)=tmp2
              g(:,i+1)=tmp(:)
              
              count=count+1
          endif
      enddo
      if(count==0) exit
      enddo
      
      return
      endsubroutine
      
      subroutine CovariancePrimary9(g,lamda,nmat,cx,var,
     & node_to_be_est_pump,nnode_pump,x,nnode,nkl)
      implicit none
      
      integer i,j,k,m,n
      
      integer nmat,node_to_be_est_pump(nnode_pump),nnode,nkl,
     & nnode_pump
      real*8 cx,var,g(nmat,nkl),Lamda(nkl),x(nnode),
     & g_full(nmat,nmat),Lamda_full(nmat)
      
      integer count
      real*8 xdl,xcen,covmod_3D,tmp2,tmp3
      real*8 rffr(nmat,nmat),tmp(nmat)
      
      tmp2=0
      tmp3=1
      do j=1,nmat
          xdl=x(node_to_be_est_pump(j))
          do n=1,nmat
              xcen=x(node_to_be_est_pump(n))
		    Rffr(n,j)=covmod_3D(xcen,xdl,tmp2,tmp2
     c               ,tmp2,tmp2,cx,tmp3,tmp3,var,7)
          enddo 
      enddo
      !open(31,file='Rffr.dat')
      !do i=1,nmat
      !    write(31,'(<nmat>(1xf15.8))') (Rffr(i,j),j=1,nmat)
      !enddo
      !close(31)
       
          ! Eigenvalue decomposition
      call dsvdcmp(Rffr,nmat,nmat,nmat,nmat,lamda_full,g_full)
      ! Sort eigenvalue and eigenvector from large to small.
      do j=1,100
      count=0
      do i=1,nmat-1
          if(lamda_full(i)<lamda_full(i+1)) then
              tmp2=lamda_full(i)
              tmp(:)=g_full(:,i)
              lamda_full(i)=lamda_full(i+1)
              g_full(:,i)=g_full(:,i+1)
              lamda_full(i+1)=tmp2
              g_full(:,i+1)=tmp(:)
              
              count=count+1
          endif
      enddo
      if(count==0) exit
      enddo
      do i=1,nkl
          lamda(i)=lamda_full(i)
          g(:,i)=g_full(:,i)
      enddo
      
      return
      endsubroutine
      
      subroutine SensiH(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & 
     & ! KLE
     & nkl,delta,
     & fflag,gf,lamdaf,Hfh,
     & sflag,gs,lamdas,Hsh,
     & aflag,ga,lamdaa,Hah,
     & nflag,gn,lamdan,Hnh,
     & tsflag,gts,lamdats,Htsh,
     & trflag,gtr,lamdatr,Htrh,
     & gp,lamdap,Hph,node_to_be_est_pump,nnode_pump)
      USE material
      implicit none
      include 'mpif.h'
      EXTERNAL :: printmessage
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! Update nhwdata, ndb
      integer nhwdaet(nctimes)
     
      ! Update time
      integer nctimes
      real*8 dt
      real*8 tomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomotimkod(nctimes),
     & tomoSimtim(Mxprnt,nctimes),tomoOuttim(Mxprnt,nctimes)
      integer tomomaxred(nctimes),tomonumtim(nctimes)
      
      ! Update event and observation wells info
      integer max_nsourc,TomoNcelsrc(nctimes,max_nsourc)
	real*8 TomoQcsrc(nctimes,max_nsourc),
     & TomoCcsrc(nctimes,max_nsourc),
     & TomoStartTime(nctimes,max_nsourc),
     & TomoendTime(nctimes,max_nsourc),
     & Tomotracstarttime(nctimes,max_nsourc),
     & tomotracendtime(nctimes,max_nsourc)
      
      ! Update observation well info
      integer max_nhead,nhead_all(nctimes),
     & Nodhead_all(nctimes,max_nhead)
      character*40 name_all(nctimes,max_nhead)
      
      ! Reset kode
      integer kode_backup(nnode),kodec_backup(nnode)
      
      ! mainsb
      integer Kode(nnode),Kodec(nconc),Locate(nnode),
     & Nconct(nnode,mband),Ndiag(nnode),Nelsrc(max_nsourc),
     & Nodb(nbndry),Nodbtc(nbtc),Nodhead(nhead),Nodel(nnode,64),
     & nodmat(nelem,9),Ntotal(nnode)
      real*8 Angnrm(nnode),Cang(nelem),Conc(nconc),Concp(nconc),
     & Concpn(nconc),Cs(nconc),Outtim(mxprnt),p(nnode),ppp(nnode),
     & p1(nnode),Q(nnode),Qsourc(max_nsourc),Q1(nnode),Q2(nnode),
     & Sang(nelem),Solflx(nconc),Te(nelem),Tn(nnode),x(nnode),
     & y(nnode),Csourc(max_nsourc),pms(nnode,nts_inv),pmsic(nnode)
      real*8 A(nnode,mband),B(nnode),Bq(nnode),Decomp(nnode,mband),
     & Pvec(nnode),Qvec(nnode),Rvec(nnode),Svec(nnode),Xvec(nnode)
      REAL*8 epsc,epsf,epsv
      INTEGER idbtc,idhead,ids,ihead,itermx 
      INTEGER itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,nbtc,
     & nhead,nconc,nelem,nmat,nnode,nout,nsourc(nctimes),nvar
      CHARACTER*20 title(20)
      REAL*8 tol,xic,xif,pulse
      integer iflag,nts,nts_inv,nhwdata
      integer lhdata(maxnhwdata)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & timeHdata(maxnhwdata)
      integer nosample,mreadh
      character*2 porw(maxnhwdata)
      real*8 ddt,DTMAX,DTMUL,TMAX,timkod
      integer MAXRED
      integer ndb,Impulse,maxnhwdata
      CHARACTER*264 filhout
      real*8 stime(max_nsourc),etime(max_nsourc),
     & tracstime(max_nsourc),tracetime(max_nsourc)
	real*8 fortime(nts)
      integer numtim,nfor,mponly,validationFlag,unconfined
	real*8  recovertime
      real*8 q_seepage_bc(nnode)
	integer kct
      real*8 simtim(mxprnt)
	integer NodMatMat(nmat,9)
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag
      integer ntpump,maxnd
      real*8 pumpt(maxnd),p_node(nnode*ntpump)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,ntBCH
      real*8 BCH_node(nnode*ntBCH),BCHt(maxnd)
      
      ! Flux. Measurement is flux.
      integer maxnhwdaet
      real*8 Q1ms(nnode,maxnhwdaet),Q2ms(nnode,maxnhwdaet)
      
      ! Moisture. Measurement is moisture.
      real*8 tnms(nnode,maxnhwdaet)
      
      ! Initial and boundary condition for tracer
      real*8 cmsic(nnode)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! KLE
      integer nkl
      real*8 delta(10)
      integer fflag
      real*8 gf(nmat,nkl),lamdaf(nkl),Hfh(maxnhwdata,nkl)
      integer sflag
      real*8 gs(nmat,nkl),lamdas(nkl),Hsh(maxnhwdata,nkl)
      integer aflag
      real*8 ga(nmat,nkl),lamdaa(nkl),Hah(maxnhwdata,nkl)
      integer nflag
      real*8 gn(nmat,nkl),lamdan(nkl),Hnh(maxnhwdata,nkl)
      integer tsflag
      real*8 gts(nmat,nkl),lamdats(nkl),Htsh(maxnhwdata,nkl)
      integer trflag
      real*8 gtr(nmat,nkl),lamdatr(nkl),Htrh(maxnhwdata,nkl)
      integer node_to_be_est_pump(nnode_pump),nnode_pump
      real*8 gp(nnode_pump*ntpump,nkl),lamdap(nkl),Hph(maxnhwdata,nkl)
      
      ! Backup
      real*8 satk_back(3,nelem),ss_back(nelem),
     & p_node_back(nnode*ntpump)
      real*8 hdatait_back(maxnhwdata)
      real*8 hdatait1(maxnhwdata),hdatait2(maxnhwdata)
      
      integer i,j,k,m,n
      
      ! Forward solver parallel
      integer ForParaFlag,ForParaFlag_back
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! KLE Perturbation or Adjoint
      integer PertAdj
      
      ! Sensitivity
      !real*8 Jfh(nmat,maxnhwdata),Jsh(nmat,maxnhwdata)
      
      
      ! Use serial to solve AX=B
      ForParaFlag_back=ForParaFlag
      ForParaFlag=0
      
      if(fflag==1) then
          ! Backup
          satk_back(1:ModDims23,:)=satk_MatGrid(1:ModDims23,:)
          hdatait_back(:)=hdatait(:)
      
      if(ForParaFlag==0) then
          call para_range(1,nkl,nprocs,myrank,istart,iend)
      else
          istart=1
          iend=nkl
      endif
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              satk_MatGrid(1,j)=satk_back(1,j)+delta(1)*gf(j,i)
              satk_MatGrid(2,j)=satk_back(2,j)+delta(1)*gf(j,i)
          enddo
          if(ModDims23==3) then
          do j=1,nmat
              satk_MatGrid(3,j)=satk_back(3,j)+delta(1)*gf(j,i)
          enddo
          endif
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            satk(1:ModDims23,j)=satk_MatGrid(1:ModDims23,n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait1,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
    !      ! Update parameter
    !      do j=1,nmat
    !          satk_MatGrid(1,j)=satk_back(1,j)-delta*gf(j,i)
    !          satk_MatGrid(2,j)=satk_back(2,j)-delta*gf(j,i)
    !      enddo
    !      do j=1, nelem
    !        n = nodmat(j,5)
    !        satk(1,j)=satk_MatGrid(1,n)
    !        satk(2,j)=satk_MatGrid(2,n)
    !      enddo
    !      if(ModDims23==3) then
    !      do j=1,nmat
    !          satk_MatGrid(3,j)=satk_back(3,j)+delta*gf(j,i)
    !      enddo
    !      do j=1, nelem
    !        n = nodmat(j,5)
    !        satk(3,j)=satk_MatGrid(3,n)
    !      enddo
    !      endif
    !      
    !      call forward(
    ! & ! Update nhwdata, ndb
    ! & nhwdaet,
    ! & 
    ! & ! Update time
    ! & nctimes,
    ! & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
    ! & tomoOuttim,tomoSimtim,tomonumtim,
    ! & 
    ! & ! Update event and observation wells info
    ! & max_nsourc,
    ! * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
    ! & tomotracstarttime,tomotracendtime,
    ! & 
    ! & ! Update observation well info
    ! & Nodhead_all,nhead_all,name_all,max_nhead,
    ! & 
    ! & ! Reset kode
    ! & kode_backup,kodec_backup,
    ! & 
    ! & ! mainsb
    ! & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
    ! &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
    ! &            Concpn,Cs,Outtim,p,ppp,p1
    ! &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
    ! &            Solflx,Te,Tn,x,y,
    ! &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
    ! &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
    ! &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
    ! &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
    ! &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
    ! &            title,tol,xic,xif,iflag,pulse,
    ! * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
    ! * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
    ! * MAXRED,
    ! * hdatait2,ndb, 
    ! * Impulse,
    ! * maxnhwdata,timeHdata,filhout,stime,etime,
    ! *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
    ! *mponly,validationFlag,    ! Validation flag
    ! *recovertime,tracstime,tracetime,
    ! *q_seepage_bc,kct,Simtim,
    ! *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
    ! *bchflag,BCH_node,ntBCH,BCHt,
    ! & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
    ! & unconfined,ForParaFlag,ModDims23,PertAdj,
    ! & cc,z,
    ! & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      !if(myrank==1) then
      !open(31,file='hdatait1.dat')
      !do j=1,nTotalHdata
      !    write(31,*) hdatait1(j)
      !enddo
      !close(31)
      !open(31,file='hdatait2.dat')
      !do j=1,nTotalHdata
      !    write(31,*) hdatait2(j)
      !enddo
      !close(31)
      !endif
          
      ! Calculate H using central difference
      ! Error is f'''*delta^2*g^3/6
      !Hfh(:,i)=(hdatait1(:)-hdatait2(:))*sqrt(lamdaf(i))/2/delta
      
      ! Calculate H using forward difference
      ! Error is f''*delta*g^2/2
      Hfh(:,i)=(hdatait1(:)-hdatait_back(:))*sqrt(lamdaf(i))/delta(1)
      
      enddo
      if(ForParaFlag==0) then
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Hfh,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif
      
      ! Convert to sensivity
    !  if(fflag==1) call HtoJ(nkl,maxnhwdata,nmat,
    ! & Hfh,Jfh,gf,lamdaf,nprocs,myrank)
    !  if(sflag==1) call HtoJ(nkl,maxnhwdata,nmat,
    ! & Hsh,Jsh,gs,lamdas,nprocs,myrank)
      
    !  if(myrank== 0) then
    !  open(777,file='Jfh_pert.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdata>(2XF19.13))') 
    ! & (Jfh(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
    !  open(777,file='Hfh.dat')
    !  do i=1,maxnhwdata
    !      write(777,'(<nkl>(2XF25.15))') 
    ! & (Hfh(i,k),k=1,nkl)
    !  enddo
    !  close(777)
    !  endif
    !  CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          satk_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            satk(1:ModDims23,j)=satk_MatGrid(1:ModDims23,n)
          enddo
      endif
      if(sflag==1) then
          ! Backup
          ss_back(:)=ss_MatGrid(:)
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              ss_MatGrid(j)=ss_back(j)+delta(2)*gs(j,i)
          enddo
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            ss(j)=ss_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H
      Hsh(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdas(i))/delta(2)
      
      !!! Add flux and conc here !!!
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Hsh,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          ss_MatGrid(:)=ss_back(:)
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            ss(j)=ss_MatGrid(n)
          enddo
      endif
      if(aflag==1) then
          !!!
          !!! For convenience, now assume alphak and alphat are identical in exp model. !!!
          !!!
          
          ! Backup
          satk_back(1:ModDims23,:)=alphak_MatGrid(1:ModDims23,:)
          ss_back(:)=alphat_MatGrid(:)
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              alphak_MatGrid(1,j)=satk_back(1,j)+delta(2)*ga(j,i)
              alphak_MatGrid(2,j)=satk_back(2,j)+delta(2)*ga(j,i)
              alphat_MatGrid(j)=ss_back(j)+delta(2)*ga(j,i)
          enddo
          if(ModDims23==3) then
          do j=1,nmat
              alphak_MatGrid(3,j)=satk_back(3,j)+delta(2)*ga(j,i)
          enddo
          endif
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            alphak(1:ModDims23,j)=alphak_MatGrid(1:ModDims23,n)
            alphat(j)=alphat_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
     
      ! Calculate H
      Hah(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdaa(i))/delta(2)
      
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Hah,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          alphak_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          alphat_MatGrid(:)=ss_back(:)
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            alphak(1:ModDims23,j)=alphak_MatGrid(1:ModDims23,n)
            alphat(j)=alphat_MatGrid(n)
          enddo
      endif
      if(nflag==1) then
          ! Backup
          satk_back(1:ModDims23,:)=betak_MatGrid(1:ModDims23,:)
          ss_back(:)=betat_MatGrid(:)
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              betak_MatGrid(1,j)=satk_back(1,j)+delta(2)*gn(j,i)
              betak_MatGrid(2,j)=satk_back(2,j)+delta(2)*gn(j,i)
              betat_MatGrid(j)=ss_back(j)+delta(2)*gn(j,i)
          enddo
          if(ModDims23==3) then
          do j=1,nmat
              betak_MatGrid(3,j)=satk_back(3,j)+delta(2)*gn(j,i)
          enddo
          endif
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            betak(1:ModDims23,j)=betak_MatGrid(1:ModDims23,n)
            betat(j)=betat_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H
      Hnh(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdan(i))/delta(2)
      
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Hnh,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          betak_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          betat_MatGrid(:)=ss_back(:)
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            betak(1:ModDims23,j)=betak_MatGrid(1:ModDims23,n)
            betat(j)=betat_MatGrid(n)
          enddo
      endif
      if(tsflag==1) then
          ! Backup
          ss_back(:)=WCS_MatGrid(:)
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              WCS_MatGrid(j)=ss_back(j)+delta(2)*gts(j,i)
          enddo
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            WCS(j)=WCS_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H
      Htsh(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdats(i))/delta(2)
      
      !!! Add flux and conc here !!!
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Htsh,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          WCS_MatGrid(:)=ss_back(:)
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            WCS(j)=WCS_MatGrid(n)
          enddo
      endif
      if(trflag==1) then
          ! Backup
          ss_back(:)=WCR_MatGrid(:)
          ss_back(:)=DLONG_MatGrid(:) !!@
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do j=1,nmat
              WCR_MatGrid(j)=ss_back(j)+delta(2)*gtr(j,i)
              DLONG_MatGrid(j)=ss_back(j)+delta(2)*gtr(j,i) !!@
              DTR_MatGrid(j)=ss_back(j)+delta(2)*gtr(j,i) !!@
          enddo
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            WCR(j)=WCR_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H
      Htrh(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdatr(i))/delta(2)
      
      !!! Add flux and conc here !!!
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Htrh,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          WCR_MatGrid(:)=ss_back(:)
          DLONG_MatGrid(:)=ss_back(:) !!@
          DTR_MatGrid(:)=ss_back(:) !!@
          do j=1, nelem
            if(ModDims23==2) n = nodmat(j,5)
            if(ModDims23==3) n = nodmat(j,9)
            WCR(j)=WCR_MatGrid(n)
            DLONG(j)=DLONG_MatGrid(n) !!@
            DTR(j)=DTR_MatGrid(n) !!@
          enddo
      endif
      
    !  if(myrank== 0) then
    !  open(777,file='Hsh.dat')
    !  do i=1,maxnhwdata
    !      write(777,'(<nkl>(2XF25.15))') 
    ! & (Hsh(i,k),k=1,nkl)
    ! enddo
    !  close(777)
    !  endif
      if(pflag==1) then
          ! Backup
          p_node_back(:)=p_node(:)
          hdatait_back(:)=hdatait(:)
      
      call para_range(1,nkl,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nkl
          
          ! Update parameter
          do k=1,ntpump
            do n=1,nnode_pump
              m=(k-1)*nnode+node_to_be_est_pump(n)
              j=(k-1)*nnode_pump+n
              p_node(m) = p_node_back(m)+delta(2)*gp(j,i)
            enddo
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H
      Hph(:,i)=(hdatait(:)-hdatait_back(:))*sqrt(lamdap(i))/delta(2)
      
      !!! Add flux and conc here !!!
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Hph,maxnhwdata,nkl,nkl)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          p_node(:)=p_node_back(:)
      endif
      
      
      ! Use serial to solve AX=B
      ! Restore
      ForParaFlag=ForParaFlag_back
      
      return
      endsubroutine
      
      subroutine forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      implicit none
      include 'mpif.h'
      EXTERNAL :: printmessage
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! Update nhwdata, ndb
      integer nhwdaet(nctimes)
     
      ! Update time
      integer nctimes
      real*8 dt
      real*8 tomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomotimkod(nctimes),
     & tomoSimtim(Mxprnt,nctimes),tomoOuttim(Mxprnt,nctimes)
      integer tomomaxred(nctimes),tomonumtim(nctimes)
      
      ! Update event and observation wells info
      integer max_nsourc,TomoNcelsrc(nctimes,max_nsourc)
	real*8 TomoQcsrc(nctimes,max_nsourc),
     & TomoCcsrc(nctimes,max_nsourc),
     & TomoStartTime(nctimes,max_nsourc),
     & TomoendTime(nctimes,max_nsourc),
     & Tomotracstarttime(nctimes,max_nsourc),
     & tomotracendtime(nctimes,max_nsourc)
      
      ! Update observation well info
      integer max_nhead,nhead_all(nctimes),
     & Nodhead_all(nctimes,max_nhead)
      character*40 name_all(nctimes,max_nhead)
      
      ! Reset kode
      integer kode_backup(nnode),kodec_backup(nnode)
      
      ! mainsb
      integer Kode(nnode),Kodec(nconc),Locate(nnode),
     & Nconct(nnode,mband),Ndiag(nnode),Nelsrc(max_nsourc),
     & Nodb(nbndry),Nodbtc(nbtc),Nodhead(nhead),Nodel(nnode,64),
     & nodmat(nelem,9),Ntotal(nnode)
      real*8 Angnrm(nnode),Cang(nelem),Conc(nconc),Concp(nconc),
     & Concpn(nconc),Cs(nconc),Outtim(mxprnt),p(nnode),ppp(nnode),
     & p1(nnode),Q(nnode),Qsourc(max_nsourc),Q1(nnode),Q2(nnode),
     & Sang(nelem),Solflx(nconc),Te(nelem),Tn(nnode),x(nnode),
     & y(nnode),Csourc(max_nsourc),pms(nnode,nts_inv),pmsic(nnode)
      real*8 A(nnode,mband),B(nnode),Bq(nnode),Decomp(nnode,mband),
     & Pvec(nnode),Qvec(nnode),Rvec(nnode),Svec(nnode),Xvec(nnode)
      REAL*8 epsc,epsf,epsv
      INTEGER idbtc,idhead,ids,ihead,itermx 
      INTEGER itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,nbtc,
     & nhead,nconc,nelem,nmat,nnode,nout,nsourc(nctimes),nvar
      CHARACTER*20 title(20)
      REAL*8 tol,xic,xif,pulse
      integer iflag,nts,nts_inv,nhwdata
      integer lhdata(maxnhwdata)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & timeHdata(maxnhwdata)
      integer nosample,mreadh
      character*2 porw(maxnhwdata)
      real*8 ddt,DTMAX,DTMUL,TMAX,timkod
      integer MAXRED
      integer ndb,Impulse,maxnhwdata
      CHARACTER*264 filhout
      real*8 stime(max_nsourc),etime(max_nsourc),
     & tracstime(max_nsourc),tracetime(max_nsourc)
	real*8 fortime(nts)
      integer numtim,nfor,mponly,validationFlag,unconfined
	real*8  recovertime
      real*8 q_seepage_bc(nnode)
	integer kct
      real*8 simtim(mxprnt)
	integer NodMatMat(nmat,9)
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag
      integer ntpump,maxnd
      real*8 pumpt(maxnd),p_node(nnode*ntpump)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,ntBCH
      real*8 BCH_node(nnode*ntBCH),BCHt(maxnd)
      
      ! Flux. Measurement is flux.
      integer maxnhwdaet
      real*8 Q1ms(nnode,maxnhwdaet),Q2ms(nnode,maxnhwdaet),
     & Q3ms(nnode,maxnhwdaet)
      
      ! Moisture. Measurement is moisture.
      real*8 tnms(nnode,maxnhwdaet)
      
      ! Initial and boundary condition for tracer
      real*8 cms(nnode,nts_inv),cmsic(nnode)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      integer i,j,k,m,n
      
      ! Forward solver parallel
      integer ForParaFlag
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! KLE Perturbation or Adjoint
      integer PertAdj
      
      
      do kct=1,nctimes
              
          ! ndb/nde: start/end column of Jfh, Rfh, Rhh, hdatait of each stress.
          ! Parallel forward
          ndb=1
          nhwdata=nhwdaet(1)
	    do i=2,kct
		  ndb=ndb+nhwdaet(i-1)
		  nhwdata=nhwdaet(i)
	    enddo
          
	    ! Update time info
          call UpdateTimeDat(kct,nctimes,kprob,Mxprnt,
     & DT,DTMAX,DTMUL,TMAX,maxred,TIMKOD,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & Outtim,Simtim,tomoOuttim,tomoSimtim,
     & numtim,tomonumtim)
          
	call UpdateSrcDat(kct,nctimes,max_nsourc,
     & Nelsrc,Qsourc,Csourc,stime,etime,tracstime,tracetime,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime)
      
          
	    
          ! Reset dt
	    ddt=dt
          
          ! Reset kode
          do i=1,nnode
              kode(i)=kode_backup(i) ! Type of flow boundary condition
          enddo
          if(kprob>=3) kodec(:)=kodec_backup(:)
          
      
      ! Main forward iteration       
      CALL MAINSB(A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc(kct),nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag                               !!!yu-li 2015.08.13
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     &	! Seepage face bc 2015.10.09, zonational method add by Rubin
     *pflag,NodMatMat,p_node,ntpump,pumpt,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,cms,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      enddo  ! End of do kct=1,nctimes
      
      return
      endsubroutine
      
      subroutine HtoJ(nkl,nTotalHdata,nmat,
     & H,Jfh,g,lamda,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      
      integer nkl,nTotalHdata,nmat
      real*8 H(nTotalHdata,nkl),Jfh(nmat,nTotalHdata),
     & g(nmat,nkl),lamda(nkl)
      
      ! Reduce cache miss
      real*8 Ht(nkl,nTotalHdata),gt(nkl,nmat),lamda2(nkl)
      
      !do i=1,nTotalHdata
      !    do j=1,nmat
      !        Jfh(j,i)=0
      !        do k=1,nkl
      !            Jfh(j,i)=Jfh(j,i)+H(i,k)*g(j,k)/lamda(k)**0.5
      !        enddo
      !    enddo
      !enddo
      
      ! Reduce cache miss
      Ht(:,:)=transpose(H(:,:))
      gt(:,:)=transpose(g(:,:))
      do k=1,nkl
          lamda2(k)=lamda(k)**0.5
      enddo
      
      do i=1,nTotalHdata
          do k=1,nkl
              Ht(k,i)=Ht(k,i)/lamda2(k)
          enddo
      enddo
      
      call para_range(1,nTotalHdata,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nTotalHdata
          do j=1,nmat
              Jfh(j,i)=0
              do k=1,nkl
                  Jfh(j,i)=Jfh(j,i)+Ht(k,i)*gt(k,j)
              enddo
          enddo
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Jfh,nmat,nTotalHdata,nTotalHdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine
      
      subroutine HtoR(nkl,nTotalHdata,nmat,
     & H,Rfh,g,lamda,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      
      integer nkl,nTotalHdata,nmat
      real*8 H(nTotalHdata,nkl),Rfh(nmat,nTotalHdata),
     & g(nmat,nkl),lamda(nkl)
      
      ! Reduce cache miss
      real*8 Ht(nkl,nTotalHdata),gt(nkl,nmat),lamda2(nkl)
      
      
      !do i=1,nTotalHdata
      !    do j=1,nmat
      !        Rfh(j,i)=0
      !        do k=1,nkl
      !            Rfh(j,i)=Rfh(j,i)+H(i,k)*g(j,k)*lamda(k)**0.5
      !        enddo
      !    enddo
      !enddo
      
      ! Reduce cache miss
      Ht(:,:)=transpose(H(:,:))
      gt(:,:)=transpose(g(:,:))
      do k=1,nkl
          lamda2(k)=lamda(k)**0.5
      enddo
      
      do i=1,nTotalHdata
          do k=1,nkl
              Ht(k,i)=Ht(k,i)*lamda2(k)
          enddo
      enddo
      
      call para_range(1,nTotalHdata,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nTotalHdata
          do j=1,nmat
              Rfh(j,i)=0
              do k=1,nkl
                  Rfh(j,i)=Rfh(j,i)+Ht(k,i)*gt(k,j)
              enddo
          enddo
      enddo
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh,nmat,nTotalHdata,nTotalHdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine
      
      subroutine rescaleH(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & 
     & ! KLE
     & nkl,delta,
     & fflag,gf,lamdaf,Hfh,
     & sflag,gs,lamdas,Hsh,
     & aflag,ga,lamdaa,Hah,
     & nflag,gn,lamdan,Hnh,
     & gp,lamdap,Hph,node_to_be_est_pump,nnode_pump)
      USE material
      implicit none
      include 'mpif.h'
      EXTERNAL :: printmessage
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! Update nhwdata, ndb
      integer nhwdaet(nctimes)
     
      ! Update time
      integer nctimes
      real*8 dt
      real*8 tomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomotimkod(nctimes),
     & tomoSimtim(Mxprnt,nctimes),tomoOuttim(Mxprnt,nctimes)
      integer tomomaxred(nctimes),tomonumtim(nctimes)
      
      ! Update event and observation wells info
      integer max_nsourc,TomoNcelsrc(nctimes,max_nsourc)
	real*8 TomoQcsrc(nctimes,max_nsourc),
     & TomoCcsrc(nctimes,max_nsourc),
     & TomoStartTime(nctimes,max_nsourc),
     & TomoendTime(nctimes,max_nsourc),
     & Tomotracstarttime(nctimes,max_nsourc),
     & tomotracendtime(nctimes,max_nsourc)
      
      ! Update observation well info
      integer max_nhead,nhead_all(nctimes),
     & Nodhead_all(nctimes,max_nhead)
      character*40 name_all(nctimes,max_nhead)
      
      ! Reset kode
      integer kode_backup(nnode),kodec_backup(nnode)
      
      ! mainsb
      integer Kode(nnode),Kodec(nconc),Locate(nnode),
     & Nconct(nnode,mband),Ndiag(nnode),Nelsrc(max_nsourc),
     & Nodb(nbndry),Nodbtc(nbtc),Nodhead(nhead),Nodel(nnode,64),
     & nodmat(nelem,9),Ntotal(nnode)
      real*8 Angnrm(nnode),Cang(nelem),Conc(nconc),Concp(nconc),
     & Concpn(nconc),Cs(nconc),Outtim(mxprnt),p(nnode),ppp(nnode),
     & p1(nnode),Q(nnode),Qsourc(max_nsourc),Q1(nnode),Q2(nnode),
     & Sang(nelem),Solflx(nconc),Te(nelem),Tn(nnode),x(nnode),
     & y(nnode),Csourc(max_nsourc),pms(nnode,nts_inv),pmsic(nnode)
      real*8 A(nnode,mband),B(nnode),Bq(nnode),Decomp(nnode,mband),
     & Pvec(nnode),Qvec(nnode),Rvec(nnode),Svec(nnode),Xvec(nnode)
      REAL*8 epsc,epsf,epsv
      INTEGER idbtc,idhead,ids,ihead,itermx 
      INTEGER itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,nbtc,
     & nhead,nconc,nelem,nmat,nnode,nout,nsourc(nctimes),nvar
      CHARACTER*20 title(20)
      REAL*8 tol,xic,xif,pulse
      integer iflag,nts,nts_inv,nhwdata
      integer lhdata(maxnhwdata)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & timeHdata(maxnhwdata)
      integer nosample,mreadh
      character*2 porw(maxnhwdata)
      real*8 ddt,DTMAX,DTMUL,TMAX,timkod
      integer MAXRED
      integer ndb,Impulse,maxnhwdata
      CHARACTER*264 filhout
      real*8 stime(max_nsourc),etime(max_nsourc),
     & tracstime(max_nsourc),tracetime(max_nsourc)
	real*8 fortime(nts)
      integer numtim,nfor,mponly,validationFlag,unconfined
	real*8  recovertime
      real*8 q_seepage_bc(nnode)
	integer kct
      real*8 simtim(mxprnt)
	integer NodMatMat(nmat,9)
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag
      integer ntpump,maxnd
      real*8 pumpt(maxnd),p_node(nnode*ntpump)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,ntBCH
      real*8 BCH_node(nnode*ntBCH),BCHt(maxnd)
      
      ! Flux. Measurement is flux.
      integer maxnhwdaet
      real*8 Q1ms(nnode,maxnhwdaet),Q2ms(nnode,maxnhwdaet)
      
      ! Moisture. Measurement is moisture.
      real*8 tnms(nnode,maxnhwdaet)
      
      ! Initial and boundary condition for tracer
      real*8 cmsic(nnode)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! KLE
      integer nkl
      real*8 delta
      integer fflag
      real*8 gf(nmat,nkl),lamdaf(nkl),Hfh(maxnhwdata,nkl)
      integer sflag
      real*8 gs(nmat,nkl),lamdas(nkl),Hsh(maxnhwdata,nkl)
      integer aflag
      real*8 ga(nmat,nkl),lamdaa(nkl),Hah(maxnhwdata,nkl)
      integer nflag
      real*8 gn(nmat,nkl),lamdan(nkl),Hnh(maxnhwdata,nkl)
      integer node_to_be_est_pump(nnode_pump),nnode_pump
      real*8 gp(nnode_pump*ntpump,nkl),lamdap(nkl),Hph(maxnhwdata,nkl)
      
      ! Backup
      real*8 satk_back(3,nelem),ss_back(nelem),
     & p_node_back(nnode*ntpump)
      real*8 hdatait_back(maxnhwdata)
      real*8 hdatait1(maxnhwdata),hdatait2(maxnhwdata)
      
      integer i,j,k,m,n
      
      ! Forward solver parallel
      integer ForParaFlag
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! KLE Perturbation or Adjoint
      integer PertAdj
      
      ! Sensitivity
      real*8 Jfh_ref(maxnhwdata),Jfh_pert(maxnhwdata)
      
      integer nn
      real*8 slope,CONST,CORR
      
      
      ! Use serial to solve AX=B
      ForParaFlag=0
      
      ! Selected element number for perturbation method
      nn=1000
          
      if(fflag==1) then
          ! Backup
          satk_back(1:ModDims23,:)=satk_MatGrid(1:ModDims23,:)
          hdatait_back(:)=hdatait(:)
          
          ! Update parameter
          satk_MatGrid(1,nn)=satk_back(1,nn)+delta
          satk_MatGrid(2,nn)=satk_back(2,nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            satk(1,j)=satk_MatGrid(1,n)
            satk(2,j)=satk_MatGrid(2,n)
          enddo
          if(ModDims23==3) then
          satk_MatGrid(3,nn)=satk_back(3,nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            satk(3,j)=satk_MatGrid(3,n)
          enddo
          endif
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait1,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate Sensitivity using forward difference
      Jfh_ref(:)=(hdatait1(:)-hdatait_back(:))/delta
      
      ! Convert to sensivity
      Jfh_pert(:)=0
      do k=1,nkl
          do i=1,maxnhwdata
              Jfh_pert(i)=Jfh_pert(i)+Hfh(i,k)*gf(nn,k)/lamdaf(k)**0.5
          enddo
      enddo
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(maxnhwdata,0,CONST,SLOPE,CORR,
     &        Jfh_ref(:),Jfh_pert(:))
      
      ! Scale to correct value
      Hfh(:,:)=Hfh(:,:)/slope
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          satk_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          do j=1, nelem
            n = nodmat(j,5)
            satk(1:ModDims23,j)=satk_MatGrid(1:ModDims23,n)
          enddo
      endif
      if(sflag==1) then
          ! Backup
          ss_back(:)=ss_MatGrid(:)
          hdatait_back(:)=hdatait(:)
          
          ! Update parameter
          ss_MatGrid(nn)=ss_back(nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            ss(j)=ss_MatGrid(n)
          enddo
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H using forward difference
      ! Error is f''*delta*g^2/2
      Jfh_ref(:)=(hdatait1(:)-hdatait_back(:))/delta
      
      ! Convert to sensivity
      Jfh_pert(:)=0
      do k=1,nkl
          do i=1,maxnhwdata
              Jfh_pert(i)=Jfh_pert(i)+Hsh(i,k)*gs(nn,k)/lamdas(k)**0.5
          enddo
      enddo
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(maxnhwdata,0,CONST,SLOPE,CORR,
     &        Jfh_ref(:),Jfh_pert(:))
      
      ! Scale to correct value
      Hsh(:,:)=Hsh(:,:)/slope
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          ss_MatGrid(:)=ss_back(:)
          do j=1, nelem
            n = nodmat(j,5)
            ss(j)=ss_MatGrid(n)
          enddo
      endif
      if(aflag==1) then
          !!!
          !!! For convenience, now assume alphak and alphat are identical in exp model. !!!
          !!!
          
          ! Backup
          satk_back(1:ModDims23,:)=alphak_MatGrid(1:ModDims23,:)
          ss_back(:)=alphat_MatGrid(:)
          hdatait_back(:)=hdatait(:)
          
          ! Update parameter
          alphak_MatGrid(1,nn)=satk_back(1,nn)+delta
          alphak_MatGrid(2,nn)=satk_back(2,nn)+delta
          alphat_MatGrid(nn)=ss_back(nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            alphak(1,j)=alphak_MatGrid(1,n)
            alphak(2,j)=alphak_MatGrid(2,n)
            alphat(j)=alphat_MatGrid(n)
          enddo
          if(ModDims23==3) then
          alphak_MatGrid(3,nn)=satk_back(3,nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            alphak(3,j)=alphak_MatGrid(3,n)
          enddo
          endif
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H using forward difference
      ! Error is f''*delta*g^2/2
      Jfh_ref(:)=(hdatait1(:)-hdatait_back(:))/delta
      
      ! Convert to sensivity
      Jfh_pert(:)=0
      do k=1,nkl
          do i=1,maxnhwdata
              Jfh_pert(i)=Jfh_pert(i)+Hah(i,k)*ga(nn,k)/lamdaa(k)**0.5
          enddo
      enddo
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(maxnhwdata,0,CONST,SLOPE,CORR,
     &        Jfh_ref(:),Jfh_pert(:))
      
      ! Scale to correct value
      Hah(:,:)=Hah(:,:)/slope
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          alphak_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          alphat_MatGrid(:)=ss_back(:)
          do j=1, nelem
            n = nodmat(j,5)
            alphak(1:ModDims23,j)=alphak_MatGrid(1:ModDims23,n)
            alphat(j)=alphat_MatGrid(n)
          enddo
      endif
      if(nflag==1) then
          ! Backup
          satk_back(1:ModDims23,:)=betak_MatGrid(1:ModDims23,:)
          ss_back(:)=betat_MatGrid(:)
          hdatait_back(:)=hdatait(:)
          
          ! Update parameter
          betak_MatGrid(1,nn)=satk_back(1,nn)+delta
          betak_MatGrid(2,nn)=satk_back(2,nn)+delta
          betat_MatGrid(nn)=ss_back(nn)+delta
          do j=1, nelem
            n = nodmat(j,5)
            betak(1,j)=betak_MatGrid(1,n)
            betak(2,j)=betak_MatGrid(2,n)
            betat(j)=betat_MatGrid(n)
          enddo
          if(ModDims23==3) then
              betak_MatGrid(3,nn)=satk_back(3,nn)+delta
              do j=1, nelem
                n = nodmat(j,5)
                betak(3,j)=betak_MatGrid(3,n)
              enddo
          endif
          
          call forward(
     & ! Update nhwdata, ndb
     & nhwdaet,
     & 
     & ! Update time
     & nctimes,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & tomoOuttim,tomoSimtim,tomonumtim,
     & 
     & ! Update event and observation wells info
     & max_nsourc,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & 
     & ! Update observation well info
     & Nodhead_all,nhead_all,name_all,max_nhead,
     & 
     & ! Reset kode
     & kode_backup,kodec_backup,
     & 
     & ! mainsb
     & A,B,Bq,Decomp,Pvec,Qvec,Rvec  !! slove flow and transport equation
     &            ,Svec,Xvec,Angnrm,Cang,Conc,Concp,
     &            Concpn,Cs,Outtim,p,ppp,p1
     &     ,Q,Qsourc,Csourc,Q1,Q2,Sang,
     &            Solflx,Te,Tn,x,y,
     &            Kode,Kodec,Locate,Nconct,Ndiag,Nelsrc,
     &            Nodb,Nodbtc,Nodhead,Nodel,nodmat,
     &            Ntotal,epsc,epsf,epsv,idbtc,idhead,ids,ihead,
     &            itermx,itschm,kfltyp,kprob,lump,mband,mxprnt,nbndry,
     &          nbtc,nhead,nconc,nelem,nmat,nnode,nout,nsourc,nvar,
     &            title,tol,xic,xif,iflag,pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,
     * nosample,porw,mreadh, dDT, DTMAX,DTMUL,TMAX,
     * MAXRED,
     * hdatait,ndb, 
     * Impulse,
     * maxnhwdata,timeHdata,filhout,stime,etime,
     *fortime,numtim,nfor,printmessage,   !JSC, sng changed to sngl?
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,maxnd,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,tnms,maxnhwdaet,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
      ! Calculate H using forward difference
      ! Error is f''*delta*g^2/2
      Jfh_ref(:)=(hdatait1(:)-hdatait_back(:))/delta
      
      ! Convert to sensivity
      Jfh_pert(:)=0
      do k=1,nkl
          do i=1,maxnhwdata
              Jfh_pert(i)=Jfh_pert(i)+Hnh(i,k)*gn(nn,k)/lamdan(k)**0.5
          enddo
      enddo
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(maxnhwdata,0,CONST,SLOPE,CORR,
     &        Jfh_ref(:),Jfh_pert(:))
      
      ! Scale to correct value
      Hnh(:,:)=Hnh(:,:)/slope
      
          ! Restore Backup
          hdatait(:)=hdatait_back(:)
          betak_MatGrid(1:ModDims23,:)=satk_back(1:ModDims23,:)
          betat_MatGrid(:)=ss_back(:)
          do j=1, nelem
            n = nodmat(j,5)
            betak(1:ModDims23,j)=betak_MatGrid(1:ModDims23,n)
            betat(j)=betat_MatGrid(n)
          enddo
      endif
      
      
      return
      endsubroutine
      
      subroutine irregular(nkl,nmat_small,MatCenter,
     & fflag,gf,lamdaf,cx,cy,cz,var,model,
     & sflag,gs,lamdas,cxs,cys,czs,vars,
     & aflag,ga,lamdaa,cxa,cya,cza,vara,
     & nflag,gn,lamdan,cxn,cyn,czn,varn,
     & tsflag,gts,lamdats,cxts,cyts,czts,varts,
     & trflag,gtr,lamdatr,cxtr,cytr,cztr,vartr,
     & ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! full domain parameters
      integer nnode,nmat,nd
      
      ! Small domain parameters
      integer nkl,nmat_small
      real*8 MatCenter(nmat_small,4)
      
      integer fflag
      real*8 gf(nmat_small,nkl),lamdaf(nkl)
      integer model
      real*8 cx,cy,cz,var
      
      integer sflag
      real*8 gs(nmat_small,nkl),lamdas(nkl)
      real*8 cxs,cys,czs,vars
      
      integer aflag
      real*8 ga(nmat_small,nkl),lamdaa(nkl)
      real*8 cxa,cya,cza,vara
      
      integer nflag
      real*8 gn(nmat_small,nkl),lamdan(nkl)
      real*8 cxn,cyn,czn,varn
      
      integer tsflag
      real*8 gts(nmat_small,nkl),lamdats(nkl)
      real*8 cxts,cyts,czts,varts
      
      integer trflag
      real*8 gtr(nmat_small,nkl),lamdatr(nkl)
      real*8 cxtr,cytr,cztr,vartr
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! nnode, nmat, nd
      !!! Currently nmat==nelem. May need to modify to nelem/=nmat.
      open(31,file='grid_irr.dat')
      READ(31,*) nmat
      read(31,*) nnode
      close(31)
      
      call irregular2(nkl,nmat_small,
     & MatCenter,
     & ! full domain parameters
     & nnode,nmat,
     & 
     & fflag,gf,lamdaf,cx,cy,cz,var,model,
     & sflag,gs,lamdas,cxs,cys,czs,vars,
     & aflag,ga,lamdaa,cxa,cya,cza,vara,
     & nflag,gn,lamdan,cxn,cyn,czn,varn,
     & tsflag,gts,lamdats,cxts,cyts,czts,varts,
     & trflag,gtr,lamdatr,cxtr,cytr,cztr,vartr,
     & ModDims23,nprocs,myrank)
      
      return
      endsubroutine
      
      subroutine irregular2(nkl,nmat_small,
     & MatCenter_small,
     & ! full domain parameters
     & nnode,nmat,
     & 
     & fflag,gf,lamdaf,cx,cy,cz,var,model,
     & sflag,gs,lamdas,cxs,cys,czs,vars,
     & aflag,ga,lamdaa,cxa,cya,cza,vara,
     & nflag,gn,lamdan,cxn,cyn,czn,varn,
     & tsflag,gts,lamdats,cxts,cyts,czts,varts,
     & trflag,gtr,lamdatr,cxtr,cytr,cztr,vartr,
     & ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      real*8 tmp
      
      integer mat_keep(nmat_small)
      
      ! full domain parameters start
      integer nfdata,nd
      integer count2,count3
      real*8 x0,x1,y0,y1,z0,z1
      real*8,allocatable:: fdata(:,:)
      
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,4)
      ! full domain parameters end
      
      integer nkl,nmat_small
      real*8 MatCenter_small(nmat_small,4)
      
      integer fflag
      real*8 gf(nmat_small,nkl),lamdaf(nkl)
      integer model
      real*8 cx,cy,cz,var
      
      integer sflag
      real*8 gs(nmat_small,nkl),lamdas(nkl)
      real*8 cxs,cys,czs,vars
      
      integer aflag
      real*8 ga(nmat_small,nkl),lamdaa(nkl)
      real*8 cxa,cya,cza,vara
      
      integer nflag
      real*8 gn(nmat_small,nkl),lamdan(nkl)
      real*8 cxn,cyn,czn,varn
      
      integer tsflag
      real*8 gts(nmat_small,nkl),lamdats(nkl)
      real*8 cxts,cyts,czts,varts
      
      integer trflag
      real*8 gtr(nmat_small,nkl),lamdatr(nkl)
      real*8 cxtr,cytr,cztr,vartr
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      if(myrank==0) then
          if(ModDims23==2) call ReadData(nnode,nmat,x,y,z,MatCenter,
     & nprocs,myrank)
          if(ModDims23==3) call ReadData_3D(nnode,nmat,x,y,z,MatCenter,
     & nprocs,myrank)
      endif
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call MPI_BCAST(x,nnode,MPI_DOUBLE_PRECISION,
     & 0,MPI_COMM_WORLD,ierr)
      call MPI_BCAST(y,nnode,MPI_DOUBLE_PRECISION,
     & 0,MPI_COMM_WORLD,ierr)
      call MPI_BCAST(z,nnode,MPI_DOUBLE_PRECISION,
     & 0,MPI_COMM_WORLD,ierr)
      call MPI_BCAST(MatCenter,4*nmat,MPI_DOUBLE_PRECISION,
     & 0,MPI_COMM_WORLD,ierr)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Calculate mat_keep
      do i=1,nmat_small
          x0=MatCenter_small(i,2)
          y0=MatCenter_small(i,3)
          z0=MatCenter_small(i,4)
          do j=1,nmat
              x1=MatCenter(j,2)
              y1=MatCenter(j,3)
              z1=MatCenter(j,4)
              if(ModDims23==2) z1=z0
              
              if(x0==x1 .and. y0==y1 .and. z0==z1) then
                  mat_keep(i)=j
                  exit
              endif
          enddo
      enddo
      
      ! Calculate mat to be deleted fdata
      ! Hard data
      nd=nmat-nmat_small
      nfdata=nd
      if(myrank==0) write(*,*) 'nd = ',nd
      if(allocated(fdata)) deallocate (fdata)
      allocate(fdata(nd,2))
      
      count2=0
      count3=0
      do i=1,nmat_small
          n=mat_keep(i)
2         count2=count2+1
          if(n/=count2) then
              count3=count3+1
              fdata(count3,1)=count2
              goto 2
          endif
      enddo
      do i=count3+1,nfdata
          count2=count2+1
          fdata(i,1)=count2
      enddo
      
      if(fflag==1) 
    ! & call irregular3(gf,lamdaf,nkl,nmat_small,mat_keep,
     & call irregular4(gf,lamdaf,nkl,nmat_small,mat_keep,
     & cx,cy,cz,var,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
      if(sflag==1) then
          tmp=1
          if(fflag==1) then
              tmp=cx-cxs
              tmp=tmp+cy-cys
              if(ModDims23==3) tmp=tmp+cz-czs
              tmp=tmp+var-vars
          endif
          if(tmp==0) then
              lamdas(:)=lamdaf(:)
              gs(:,:)=gf(:,:)
          else
    !  call irregular3(gs,lamdas,nkl,nmat_small,mat_keep,
      call irregular4(gs,lamdas,nkl,nmat_small,mat_keep,
     & cxs,cys,czs,vars,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
          endif
      endif
      if(aflag==1) then
          tmp=1
          if(fflag==1) then
              tmp=cx-cxa
              tmp=tmp+cy-cya
              if(ModDims23==3) tmp=tmp+cz-cza
              tmp=tmp+var-vara
          endif
          if(tmp==0) then
              lamdaa(:)=lamdaf(:)
              ga(:,:)=gf(:,:)
          else
    !  call irregular3(gs,lamdas,nkl,nmat_small,mat_keep,
      call irregular4(ga,lamdaa,nkl,nmat_small,mat_keep,
     & cxa,cya,cza,vara,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
          endif
      endif
      if(nflag==1) then
          tmp=1
          if(fflag==1) then
              tmp=cx-cxn
              tmp=tmp+cy-cyn
              if(ModDims23==3) tmp=tmp+cz-czn
              tmp=tmp+var-varn
          endif
          if(tmp==0) then
              lamdan(:)=lamdaf(:)
              gn(:,:)=gf(:,:)
          else
    !  call irregular3(gs,lamdas,nkl,nmat_small,mat_keep,
      call irregular4(gn,lamdan,nkl,nmat_small,mat_keep,
     & cxn,cyn,czn,varn,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
          endif
      endif
      if(tsflag==1) then
          tmp=1
          if(fflag==1) then
              tmp=cx-cxts
              tmp=tmp+cy-cyts
              if(ModDims23==3) tmp=tmp+cz-czts
              tmp=tmp+var-varts
          endif
          if(tmp==0) then
              lamdats(:)=lamdaf(:)
              gts(:,:)=gf(:,:)
          else
    !  call irregular3(gs,lamdas,nkl,nmat_small,mat_keep,
      call irregular4(gts,lamdats,nkl,nmat_small,mat_keep,
     & cxts,cyts,czts,varts,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
          endif
      endif
      if(trflag==1) then
          tmp=1
          if(fflag==1) then
              tmp=cx-cxtr
              tmp=tmp+cy-cytr
              if(ModDims23==3) tmp=tmp+cz-cztr
              tmp=tmp+var-vartr
          endif
          if(tmp==0) then
              lamdatr(:)=lamdaf(:)
              gtr(:,:)=gf(:,:)
          else
    !  call irregular3(gs,lamdas,nkl,nmat_small,mat_keep,
      call irregular4(gtr,lamdatr,nkl,nmat_small,mat_keep,
     & cxtr,cytr,cztr,vartr,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
          endif
      endif
      
      if(allocated(fdata)) deallocate (fdata)
      
      return
      endsubroutine
      
      subroutine ReadData(nnode,nmat,x,y,z,MatCenter,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! full domain parameters start
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,4)
      ! full domain parameters end
      
      integer i,j,k,m,n
      integer nodmat(nmat,9)
      
      
      !open(31,file='irregular.dat')
      !READ(31,*)
      
      ! x,y,z
      open(31,file='node_irr.dat')
	do i=1,nnode
		READ(31,*) n,X(i),Y(i)
	enddo
      close(31)
      
      ! MatCenter
      open(31,file='element_irr.dat')
	do i=1,nmat
		read(31,*) n,(nodmat(i,j),j=1,5)
	enddo
      close(31)
      !call CompMatCenter(nodmat,nmat,x,y,z,nnode,MatCenter)
      call MatCenter0(MatCenter,nmat,nodmat,
     & x,y,z,nnode,nprocs,myrank,0)
      
      return
      endsubroutine
      
      subroutine ReadData_3D(nnode,nmat,x,y,z,MatCenter,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! full domain parameters start
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,4)
      ! full domain parameters end
      
      integer i,j,k,m,n
      integer nodmat(nmat,9)
      
      
      !open(31,file='irregular.dat')
      !READ(31,*)
      
      ! x,y,z
      open(31,file='node_irr.dat')
	do i=1,nnode
		READ(31,*) n,X(i),Y(i),Z(i)
	enddo
      close(31)
      
      ! MatCenter
      open(31,file='element_irr.dat')
	do i=1,nmat
		read(31,*) n,(nodmat(i,j),j=1,9)
	enddo
      close(31)
      !call CompMatCenter(nodmat,nmat,x,y,z,nnode,MatCenter)
      call MatCenter_3D(MatCenter,nmat,nodmat,
     & x,y,z,nnode,nprocs,myrank,0)
      
      return
      endsubroutine
      
      subroutine irregular4(g_small,lamda,nkl,nmat_small,mat_keep,
     & cx,cy,cz,var,model,
     & ! full domain parameters
     & nfdata,fdata,nd,
     & nnode,nmat,x,y,z,MatCenter,
     & 
     & ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer nkl,nmat_small,mat_keep(nmat_small)
      real*8 g_small(nmat_small,nkl),lamda(nkl)
      
      ! full domain parameters start
      integer model
      real*8 cx,cy,cz,var
      
      integer nfdata,nd
      real*8 fdata(nd,2)
      
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,4)
      ! full domain parameters end
      
      integer i,j,k,m,n
      
      real*8 g(nmat,nkl),tmp
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! Generate g and lamda using the full domain
    !  call CovariancePrimary5(g,lamda,nkl,cx,cy,cz,var,
    ! & nnode,nmat,x,y,z,MatCenter)
      call CovariancePrimary7(g,lamda,nkl,cx,cy,cz,var,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
      
      ! Rescale lamda_small
      !tmp=0
      !do i=1,nkl
      !    tmp=tmp+lamda(i)
      !enddo
      !lamda=lamda/tmp*nmat_small*var
      
      ! Construct g_small=coef*g
      do i=1,nkl
          do j=1,nmat_small
              n=mat_keep(j)
              g_small(j,i)=g(n,i)
          enddo
      enddo
      
      return
      endsubroutine
      
      subroutine CompMatCenter(nodmat,nmat,x,y,z,nnode,MatCenter)
      implicit none
      
      integer nmat,nnode,nodmat(nmat,9)
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,4)
      
      integer n,n1,n2,n3,n4
      integer nus
      real*8 xnc,ync,znc
      
      
	do n=1,nmat
	    nus=8
	    !if(nodmat(n,7)==0) nus=6 
	    !if(nodmat(n,5)==0) nus=4 
          IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
          IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
          if(nus==8) then
              xnc=(x(nodmat(n,2))+x(nodmat(n,1)))/2.
              ync=(y(nodmat(n,5))+y(nodmat(n,1)))/2.
              znc=(z(nodmat(n,4))+z(nodmat(n,1)))/2.
          elseif(nus==6) then
              xnc=(x(nodmat(n,1))+x(nodmat(n,2))+x(nodmat(n,3)))/3.
              ync=(y(nodmat(n,1))+y(nodmat(n,2))+y(nodmat(n,3)))/3.
              znc=(z(nodmat(n,4))+z(nodmat(n,1)))/2.
          elseif(nus==4) then
              n1=nodmat(n,1)
              n2=nodmat(n,2)
              n3=nodmat(n,3)
              n4=nodmat(n,4)
              xnc=(x(n1)+x(n2)+x(n3)+x(n4))/nus
              ync=(y(n1)+y(n2)+y(n3)+y(n4))/nus
              znc=(z(n1)+z(n2)+z(n3)+z(n4))/nus
          endif
          
          MatCenter(n,2)=xnc
          MatCenter(n,3)=ync
          MatCenter(n,4)=znc
      enddo
      
      return
      endsubroutine CompMatCenter
      
      subroutine FirstCokrig8(nkl,nmat,nnode,x,y,z,
     & MatCenter,ferr,maxnd,model,
     & fflag,gf,lamdaf,estf,Rffr_dia,cx,cy,cz,var,nfdata,fdata,
     & sflag,gs,lamdas,ests,Rssr_dia,cxs,cys,czs,vars,nsdata,sdata,
     & ModDims23,nprocs,myrank)
      use material
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer i,j,k,m,n
      
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,3)
      
      integer nkl,model,maxnd
      real*8 ferr
      
      integer fflag
      real*8 gf(nmat,nkl),lamdaf(nkl),estf(nmat),Rffr_dia(nmat)
      integer nfdata
      real*8 fdata(maxnd,2),cx,cy,cz,var
      
      integer sflag
      real*8 gs(nmat,nkl),lamdas(nkl),ests(nmat),Rssr_dia(nmat)
      integer nsdata
      real*8 sdata(maxnd,2),cxs,cys,czs,vars
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      if(fflag==1 .and. nfdata>0) then
          ! Convert hard data from normal scale to perturbation ln.
          do i=1,nfdata
              n=fdata(i,1)
              fdata(i,2)=log(fdata(i,2))-log(satk(1,n))
          enddo
          
          call FirstCokrig9(nkl,nmat,nnode,x,y,z,
     & MatCenter,ferr,maxnd,model,
     & gf,lamdaf,estf,Rffr_dia,cx,cy,cz,var,nfdata,fdata,
     & ModDims23,nprocs,myrank)
          
          ! Convert hard data from perturbation ln to normal scale.
          do i=1,nfdata
              n=fdata(i,1)
              fdata(i,2)=exp(fdata(i,2)+log(satk(1,n)))
          enddo
      endif
      if(sflag==1 .and. nsdata>0) then
          ! Convert hard data from normal scale to perturbation ln.
          do i=1,nsdata
              n=sdata(i,1)
              sdata(i,2)=log(sdata(i,2))-log(ss(n))
          enddo
          
          call FirstCokrig9(nkl,nmat,nnode,x,y,z,
     & MatCenter,ferr,maxnd,model,
     & gs,lamdas,ests,Rssr_dia,cxs,cys,czs,vars,nsdata,sdata,
     & ModDims23,nprocs,myrank)
          
          ! Convert hard data from perturbation ln to normal scale.
          do i=1,nsdata
              n=sdata(i,1)
              sdata(i,2)=exp(sdata(i,2)+log(ss(n)))
          enddo
      endif
      
      return
      endsubroutine
      
      subroutine FirstCokrig9(nkl,nmat,nnode,x,y,z,
     & MatCenter,ferr,maxnd,model,
     & g,lamda,est,Rffr_dia,cx,cy,cz,var,nfdata,fdata,
     & ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer nnode,nmat
      real*8 x(nnode),y(nnode),z(nnode),MatCenter(nmat,3)
      
      integer i,j,k,m,n
      
      ! LU Decomposition
      integer method
      real*8 L(nfdata,nfdata) ! Could store half of matrix as Rffr !!! Yu-Li 2017.05.02
      
      ! QR Decomposition
      real*8 c(nfdata),a(nfdata,nfdata)
      
      integer nkl
      real*8 ferr
      
      real*8 g(nmat,nkl),lamda(nkl),est(nmat),Rffr_dia(nmat),
     & Rff(nfdata,nfdata),H(maxnd,nkl)
      
      integer nfdata,maxnd
      real*8 fdata(maxnd,2)
      
      integer model
      real*8 cx,cy,cz,var
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! Temp
      real*8 tmp(nfdata)
      
      character*2 porw(nfdata)
      
      
      ! Generate Rff using the full domain
      call CovariancePrimary6(Rff,MatCenter,nmat,
     & cx,cy,cz,var,model,nfdata,fdata,maxnd,
     & ModDims23,nprocs,myrank)
      
      ! Decompose Rff
      porw(:)='p'
      call invRhh(Rff,nfdata,ferr,porw,
     & 0,Rff,
     & method,L,a,c,
     * nprocs,myrank)
      
      ! Update est, g, lamda
      ! Construct Hfh=coef*g*lamda^0.5
      do i=1,nkl
          do j=1,nfdata
              n=fdata(j,1)
              H(j,i)=g(n,i)*lamda(i)**0.5
          enddo
      enddo
      
      ! Update est
    !  call Update_est2(fdata,nfdata,maxnd,nmat,nkl,
    ! & method,L,a,c,
    ! * nprocs,myrank,
    ! * est,g,lamda,H)
      tmp(:)=0
      call SuccCokrig_ROSLE_update_est2(nmat,nnode,
     c fdata(1:nfdata,:),tmp,nfdata,
     & nprocs,myrank,
     & method,a,L,c,
     & nkl,est,g,lamda,H,Rffr_dia,fdata,0)
      
      ! Update g, lamda
    !  call Update_lamda_g(nfdata,nmat,nkl,
    ! & method,L,a,c,
    ! & weights,
    ! * nprocs,myrank,
    ! * g,lamda,H,Rffr_dia)
      call SuccCokrig_ROSLE_update_lamda_g(nmat,
     c nfdata,nprocs,myrank,
     & method,L,a,c,
     & nkl,g,lamda,H,Rffr_dia)
      
      return
      endsubroutine
      
      subroutine CovariancePrimary6(Rff,MatCenter,nmat,
     & cx,cy,cz,var,model,nfdata,fdata,nd,
     & ModDims23,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      ! full domain parameters start
      integer model
      real*8 cx,cy,cz,var
      
      integer nfdata,nd
      real*8 fdata(nd,2)
      
      integer nmat
      real*8 MatCenter(nmat,3)
      ! full domain parameters end
      
      real*8 Rff(nfdata,nfdata)
      
      integer i,j,k,m,n
	real*8 xnc,ync,znc,xnnc,ynnc,znnc,ka,kb,covmod_3D
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
	call para_range(1,nfdata,nprocs,myrank,istart,iend)
      do i=istart,iend
	!do i=1,nfdata
          ka = int(fdata(i,1))
          xnc=MatCenter(ka,1)
          ync=MatCenter(ka,2)
          znc=MatCenter(ka,3)
         
          do j=1,nfdata
			kb = int(fdata(j,1))
			xnnc=MatCenter(kb,1)
              ynnc=MatCenter(kb,2)
              znnc=MatCenter(kb,3)
		    
              if(ModDims23==2) znnc=znc
              Rff(j,i)=covmod_3D(xnnc,xnc,ynnc,ync,znnc,znc,
     +			 cx,cy,cz,var,model)
			!Rff(j,i)=Rff(i,j)
		enddo
      enddo
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rff,nfdata,nfdata,nfdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine
