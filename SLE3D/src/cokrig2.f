* COKRIG2
* Use residual covariances and cross-covariances to cokrig
* iterative estimates of parameters.  Also update residual
* covariances for next iteration
      subroutine cokrig2(x,y,nodmat,nelem,
     c nnode,nsolver,hdata,hdatait,iout,porw,werr,maxnhwdata,
     c printmessage,nmat,
     & MethodFlag,L,a,c,
     & hflag,Rhhr,Rhhr_dia,esth,
     & isize,fftFlag,ncompfft, 
     & fflag,Rfh,Rffr,Rffr_fft,Rffr_dia,Estf,
     % nfdata,lfdata,fdata,
     & sflag,Rsh,Rssr,Rssr_fft,Rssr_dia,ests,
     % nsdata,lsdata,sdata,
     & aflag,Rah,Raar,Raar_fft,Raar_dia,Esta,
     % nadata,ladata,adata,
     & nflag,Rnh,Rnnr,Rnnr_fft,Rnnr_dia,estn,
     % nndata,lndata,vndata,
     & tsflag,Rtsh,Rtstsr,Rtstsr_fft,Rtstsr_dia,Estts,
     % ntsdata,ltsdata,tsdata,
     & trflag,Rtrh,Rtrtrr,Rtrtrr_fft,Rtrtrr_dia,esttr,
     % ntrdata,ltrdata,trdata,
     * pflag,Rph_node,Rppr_node,Rppr_size,estp,pdata,npdata,
     & pdata_In_pumpt,ntpump,nnode_pump,node_to_be_est_pump,Rppr_dia,
     * bchflag,Roh_node,Roor_node,Roor_size,estBCH,BCHdata,nBCHdata,
     & BCHdata_In_BCHt,ntBCH,nnode_BCH,node_to_be_est_BCH,Roor_dia,
     & nprocs,myrank)
      use sle_dims
     
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnhwdata,nsolver,
     & nelem,nnode,Nodmat(Nelem,9),iout
      character*2 porw(maxnhwdata)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      real*8 x(nnode),y(nnode)
      
      real*8 werr,bigdif,tmp,bigdif_zone(5),tmp_zone(5)
      
	integer nmat,MatGridNum
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	real*8 Estf(nmat),ests(nmat),
     & Esta(nmat),estn(nmat),
     & Estts(nmat),esttr(nmat)
	real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     & Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     & Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      
      integer*8 isize
	real*8 Rffr(isize),Rssr(isize),Raar(isize),
     & Rnnr(isize),Rtstsr(isize),Rtrtrr(isize)
      
      ! Rffr fft compression
      integer fftFlag,ncompfft
      real*8 Rffr_fft(ncompfft,3,nmat),Rssr_fft(ncompfft,3,nmat),
     & Raar_fft(ncompfft,3,nmat),Rnnr_fft(ncompfft,3,nmat),
     & Rtstsr_fft(ncompfft,3,nmat),Rtrtrr_fft(ncompfft,3,nmat)
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      !real*8 Rhh(maxnhwdata,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size),Rppr_dia(nnode_pump*ntpump)
      real*8 estp(nnode_pump*ntpump)
      integer ntpump
      integer npdata,pdata_In_pumpt(maxnd)
      real*8 pdata(maxnd,2)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size),Roor_dia(nnode_BCH*ntBCH)
      real*8 estBCH(nnode_BCH*ntBCH)
      integer ntBCH
      integer nBCHdata,BCHdata_In_BCHt(maxnd)
      real*8 BCHdata(maxnd,2)
      
      integer i,j,k,kk,kkk,n
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      ! Could store L and U in A if use cholesky
      real*8 L(maxnhwdata,maxnhwdata),a(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      ! Hard data
      integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
      real*8 fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),
     & vndata(maxnd,2),tsdata(maxnd,2),trdata(maxnd,2)
      integer lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 Rhhr(maxnhwdata,maxnhwdata),Rhhr_dia(maxnhwdata),
     & esth(maxnhwdata)
      
        
      !Start SimSLE
      !-----------------------------------zonation method-----------------------------!rubin
* COKRIG f *********************************************************
        if(fflag==1)then
          ! Rfh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rfh,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Rffr_dia,Rffr,Estf,
     c                maxnhwdata,fdata,nfdata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rfh,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Rffr_dia,Rffr_fft,ncompfft,
    ! c          Estf,maxnhwdata,fdata,nfdata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif ! End of if(fflag==1)
* COKRIG s *********************************************************
        if (sflag==1) then
          ! Rsh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rsh,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Rssr_dia,Rssr,ests,
     c                maxnhwdata,sdata,nsdata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rsh,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Rssr_dia,Rssr_fft,ncompfft,
    ! c          ests,maxnhwdata,sdata,nsdata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif
* COKRIG a *********************************************************
        if (aflag==1) then
          ! Rsh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rah,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Raar_dia,Raar,Esta,
     c                maxnhwdata,adata,nadata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rah,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Raar_dia,Raar_fft,ncompfft,
    ! c          Esta,maxnhwdata,adata,nadata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif
* COKRIG n *********************************************************
        if (nflag==1) then
          ! Rsh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rnh,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Rnnr_dia,Rnnr,estn,
     c                maxnhwdata,vndata,nndata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rnh,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Rnnr_dia,Rnnr_fft,ncompfft,
    ! c          estn,maxnhwdata,vndata,nndata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif
* COKRIG ts *********************************************************
        if (tsflag==1) then
          ! Rsh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rtsh,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Rtstsr_dia,Rtstsr,Estts,
     c                maxnhwdata,tsdata,ntsdata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rtsh,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Rtstsr_dia,Rtstsr_fft,ncompfft,
    ! c          Estts,maxnhwdata,tsdata,ntsdata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif
* COKRIG tr *********************************************************
        if (trflag==1) then
          ! Rsh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rtrh,nodmat,nmat,
     c 		  nnode,hdata,hdatait,isize,Rtrtrr_dia,Rtrtrr,esttr,
     c                maxnhwdata,trdata,ntrdata,MethodFlag,L,a,c,
     c                printmessage,nprocs,myrank)
            else
    !      call SuccCokrig_fft(Rhh,Rtrh,x,y,nodmat,nmat,
    ! c 		  nnode,nsolver,hdata,hdatait,Rtrtrr_dia,Rtrtrr_fft,ncompfft,
    ! c          esttr,maxnhwdata,trdata,ntrdata,
    ! c                printmessage,nprocs,myrank)
            endif
        endif
* COKRIG p *********************************************************
        if (pflag==1) then
      ! Reduce the order of magnitude of Rph
      !      k=maxval(abs(Rph_node))
      !      kk=maxval(abs(Rfh))
      !      kkk=k/kk
      !do i=1,nnode*ntpump
      !    do j=1,nnode*ntpump!maxnhwdata
      !  Rph_node(i,j)=Rph_node(i,j)/100
      !    enddo
      !enddo
      !Add stabilizer on the diagonal term 
      !do i=1,maxnhwdata
        !Rhh(i,i)=Rhh(i,i)*(1+werr*100000) ! If obs data dimensions or orders of magnitude are different.
      !  Rhh(i,i)=Rhh(i,i)*(1+werr*1) ! If obs data dimensions or orders of magnitude are different.
      !  !Rhh(i,i)=Rhh(i,i)+tmp ! If obs data dimensions or orders of magnitude are identical.
      !enddo
          ! Rph
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Rph_node,nodmat,nnode_pump*ntpump,
     c 	      nnode,hdata,hdatait,Rppr_size,Rppr_dia,Rppr_node,estp,
     c                maxnhwdata,pdata,0,MethodFlag,L,a,c,
     c printmessage,nprocs,myrank)
            else
                
            endif
          
          do n=1,npdata
            do i=1,nnode_pump
              if(node_to_be_est_pump(i)==nint(pdata(n,1))) then
                  j=(pdata_In_pumpt(n)-1)*nnode_pump+i
                  estp(j)=0
                  exit
              endif
            enddo
          enddo
        endif
* COKRIG BCH *********************************************************
        if (bchflag==1) then
          ! Roh
            if(fftFlag/=1) then
          call SuccCokrig_update_est2(Roh_node,nodmat,nnode_BCH*ntBCH,
     c 	      nnode,hdata,hdatait,Roor_size,Roor_dia,Roor_node,estBCH,
     c                maxnhwdata,BCHdata,0,MethodFlag,L,a,c,
     c printmessage,nprocs,myrank)
            else
                
            endif
          
          do n=1,nBCHdata
            do i=1,nnode_BCH
              if(node_to_be_est_BCH(i)==nint(BCHdata(n,1))) then
                  j=(BCHdata_In_BCHt(n)-1)*nnode_BCH+i
                  estBCH(j)=0
                  exit
              endif
            enddo
          enddo
        endif
      

      return
      endsubroutine cokrig2
**************************************************************************
**************************************************************************
!*****successive cokriging estimation
	subroutine SuccCokrig0(Rhh,Rsh,x,y,nodmat,nelem,nnode,
     c 				nsolver,hdata,hdatait,isize,Rssr,ests,
     c   maxnhwdata,sdata,nsdata,printmessage,nprocs,myrank)
      use sle_dims
	implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,nnode,nsolver,maxnhwdata,nsdata
	integer Nodmat(Nelem,9)
	real*8 Rhh(maxnhwdata,maxnhwdata),Rsh(nelem,maxnhwdata)
	real*8 ests(nelem),x(nnode),y(nnode)
	real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 est,dif,sumhs,tmpp
	real*8 sdata(maxnd,2)
	integer minind,ind,itask
	integer i,j,n,nmd,nn
	real*8 xnc,ync
      integer*8 isize
	real*8 Rssr(isize)
	CHARACTER*128 string
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata),v(maxnhwdata,maxnhwdata)
	real*8 x2(maxnhwdata),wts(maxnhwdata),zv(maxnhwdata)
	integer ipvt(maxnhwdata)
      
      integer MethodFlag
      
      
	nmd=maxnhwdata
	
!*****a(i,j):left hand side matrix
	do i=1,maxnhwdata
		do j=1,maxnhwdata
			a(i,j)=Rhh(i,j)
		enddo
      enddo
      
!**********************************************************************************************
      MethodFlag=1
      if(MethodFlag==1) then
          ! Solve inverse A one time only, parallel, update Rffr
          
          ! Solve inverse A. Stored in v.
          !CALL MIGS_para(A,maxnhwdata,v,ipvt,nprocs,myrank)
          !CALL inverse(a,v,maxnhwdata,nprocs,myrank)
          v(:,:)=a(:,:)
          
          call para_range(1,nelem,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nelem
* estimation location cross-covariance vector at this element
              ! Solve krig weighting wts=inverse(Rhh)*Rfh
              do i=1,maxnhwdata
                  wts(i)=0
                  do j=1,maxnhwdata
                      wts(i)=wts(i)+v(i,j)*Rsh(n,j)
                  enddo
              enddo
         
              est=0.
              do i=1,maxnhwdata
                  dif=hdata(i,2)-hdatait(i)
                  ! Update estimated hydraulic properties.
                  ! f^(i) = f^(i-1) + mu(h-h*)
                  est=est+wts(i)*dif ! update K
              enddo  
             ests(n)=ests(n)+est
         
*------- Calculate residual Rssr covariance matrix
              do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                  sumhs=0.
                  do i=1,maxnhwdata
                      sumhs=sumhs+wts(i)*Rsh(nn,i)
                  enddo
                  Rssr(n*(n-1)/2+nn)=Rssr(n*(n-1)/2+nn)-sumhs
              enddo
              i=n*(n-1)/2+n
              if(Rssr(i).lt.0.0) Rssr(i)=0.0
          enddo ! End of n=1,nelem
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,ests,nelem)
          call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      else
          ! Solve inverse A multiple times, no parallel, update Rffr
      if(nsolver.eq.2)call dsvdcmp(a,maxnhwdata,maxnhwdata,nmd,nmd,zv,v)  ! nmd=maxnhwdata
      minind =9999999
* cokrig an estimate for each element
      do n=1,nelem
* estimation location cross-covariance vector at this element
         do i=1,maxnhwdata
               b(i)=Rsh(n,i)                               ! pressure head, Rfh
         enddo   
         if(nsolver.eq.2)then
            call dsvbksb(a,zv,v,maxnhwdata,maxnhwdata,nmd,nmd,b,x2)        !a(maxnhwdata,maxnhwdata),b(maxnhwdata),v(maxnhwdata,maxnhwdata)
            est=0.                                                    !zv(maxnhwdata),x2(maxnhwdata),wts(maxnhwdata)
            do i=1,maxnhwdata
               dif=hdata(i,2)-hdatait(i)
               ! Update estimated hydraulic properties.
               ! f^(i) = f^(i-1) + mu(h-h*)
               est=est+x2(i)*dif                                       !update K
               wts(i)=x2(i)                                            !Wjo
            enddo
         elseif(nsolver.eq.1)then   
            itask=n
            call dgefs(a,nmd,maxnhwdata,b,itask,ind,zv,ipvt)
            if(ind.lt.minind) minind=ind
            est=0
            do i=1,maxnhwdata
               dif=hdata(i,2)-hdatait(i)
               est=est+b(i)*dif
               wts(i)=b(i) !wts: krig weight
            enddo
         else
          call printmessage('check sle.con nsolver, should be 1 or 2')
            return
         endif   
         ests(n)=ests(n)+est
	!if( est>7.0) then
	!continue
	!endif
         
*------- Calculate residual Rssr covariance matrix
         do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
            sumhs=0.
            do i=1,maxnhwdata
                  tmpp=wts(i)*Rsh(nn,i)
                  sumhs=sumhs+tmpp
            enddo                           !maxnhwdata
            Rssr(n*(n-1)/2+nn)=Rssr(n*(n-1)/2+nn)-sumhs
            if(n.eq.nn .and. Rssr(n*(n-1)/2+nn).lt.0.0) then
              Rssr(n*(n+1)/2)=0.0 
            endif
         enddo   
      enddo ! End of n=1,nelem
      if(nsolver.eq.1) then
		WRITE (string,*) 'cokrig2 f solution significant digits',minind
	CALL PRINTMESSAGE(string)  
      endif
      endif ! End of if (MethodFlag==1) then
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
	endsubroutine SuccCokrig0
**************************************************************************
**************************************************************************
!*****successive cokriging estimation
	subroutine SuccCokrig_update_est(Rsh,nodmat,nelem,nnode,
     c hdata,hdatait,isize,Rssr_dia,Rssr,ests,
     c maxnhwdata,sdata,nsdata,MethodFlag,L,a,c,
     & printmessage,nprocs,myrank)
      use sle_dims
	implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,nnode,maxnhwdata,nsdata,Nodmat(Nelem,9)
	real*8 Rsh(nelem,maxnhwdata),ests(nelem),sdata(maxnd,2),
     & hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & est,dif(maxnhwdata)
      integer*8 isize
	real*8 Rssr(isize),Rssr_dia(nelem)
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8,allocatable:: Rsh2(:,:)
      
      
!**********************************************************************************************
      call para_range(1,nelem,nprocs,myrank,istart,iend)
      ! Grab Rsh out to reduce the cache miss.
      if(allocated(Rsh2)) deallocate (Rsh2)
      allocate(Rsh2(maxnhwdata,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,maxnhwdata
              Rsh2(j,nn)=Rsh(n,j)
          enddo
      enddo
      !! Reduce cache miss
      do i=1,maxnhwdata
          dif(i)=hdata(i,2)-hdatait(i)
      enddo 
      do n=istart,iend
      !do n=1,nelem
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=Rsh2(i,nn)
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
          
          est=0.
          do i=1,maxnhwdata
              !dif=hdata(i,2)-hdatait(i)
              ! Update estimated hydraulic properties.
              ! f^(i) = f^(i-1) + mu(h-h*)
              est=est+wts(i)*dif(i) ! update K
          enddo  
          ests(n)=ests(n)+est
      enddo ! End of n=1,nelem
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,ests,nelem)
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
	subroutine SuccCokrig_update_est2(Rsh,nodmat,nelem,nnode,
     c hdata,hdatait,isize,Rssr_dia,Rssr,ests,
     c maxnhwdata,sdata,nsdata,MethodFlag,L,a,c,
     & printmessage,nprocs,myrank)
      use sle_dims
	implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,nnode,maxnhwdata,nsdata,Nodmat(Nelem,9)
	real*8 Rsh(nelem,maxnhwdata),ests(nelem),sdata(maxnd,2),
     & hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & est,dif(maxnhwdata)
      integer*8 isize
	real*8 Rssr(isize),Rssr_dia(nelem)
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8,allocatable:: Rsh2(:,:)
      
      
!**********************************************************************************************
      call para_range(1,nelem,nprocs,myrank,istart,iend)
      ! Grab Rsh out to reduce the cache miss.
      if(allocated(Rsh2)) deallocate (Rsh2)
      allocate(Rsh2(maxnhwdata,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,maxnhwdata
              Rsh2(j,nn)=Rsh(n,j)
          enddo
      enddo
      !! Reduce cache miss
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
          call LUdecomp3(maxnhwdata,L,dif,wts)
      endif
      do n=istart,iend
      !do n=1,nelem
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=Rsh2(i,nn)
          enddo 
          
          est=0.
          do i=1,maxnhwdata
              !dif=hdata(i,2)-hdatait(i)
              ! Update estimated hydraulic properties.
              ! f^(i) = f^(i-1) + mu(h-h*)
              est=est+wts(i)*b(i) ! update K
          enddo  
          ests(n)=ests(n)+est
      enddo ! End of n=1,nelem
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,ests,nelem)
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
	subroutine SuccCokrig_update_Rffr(Rsh,Rssr_dia,Rssr,
     c nelem,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,maxnhwdata
	real*8 Rsh(nelem,maxnhwdata)
      integer*8 isize
	real*8 Rssr(isize),Rssr_dia(nelem)
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8,allocatable:: Rsh2(:,:)
      
      
!**********************************************************************************************
      !call para_range(1,nelem,nprocs,myrank,istart,iend)
	call para_range_Rffr(nelem,isize,nprocs,myrank,istart,iend)
      ! Grab Rsh out to reduce the cache miss.
      if(allocated(Rsh2)) deallocate (Rsh2)
      allocate(Rsh2(maxnhwdata,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,maxnhwdata
              Rsh2(j,nn)=Rsh(n,j)
          enddo
      enddo
      do n=istart,iend
      !do n=1,nelem
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=Rsh2(i,nn)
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
          
*------- Calculate residual Rssr covariance matrix
          do i=1,maxnhwdata
              do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                  j=n*(n-1)/2+nn
                  Rssr(j)=Rssr(j)-wts(i)*Rsh(nn,i)
              enddo
          enddo
          i=n*(n-1)/2+n
          if(Rssr(i).lt.0.0) Rssr(i)=0.0
          Rssr_dia(n)=Rssr(i)
      enddo ! End of n=1,nelem
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
      !call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)
      call SendInfo_r8_Rffr2(nprocs,Rssr,nelem,isize)
      !call SendInfo_r8_Rffr_dia(nprocs,Rssr_dia,nelem,isize)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      ! Bugs in SendInfo_r8_Rffr_dia, need to be fixed. yuli 2018.07.23
      do n=1,nelem
          i=n*(n-1)/2+n
          Rssr_dia(n)=Rssr(i)
      enddo
!**********************************************************************************************
      
	return
	endsubroutine
      subroutine SuccCokrig_update_Rffr2(Rsh,Rssr_dia,Rssr,
     c nelem,maxnhwdata,isize,
     c MethodFlag,L,a,c,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,maxnhwdata
	real*8 Rsh(nelem,maxnhwdata)
      integer*8 isize,kk,kk2
	real*8 Rssr(isize),Rssr_dia(nelem)
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata)
	real*8 wts(maxnhwdata)
      
      integer MethodFlag
      
	integer i,j,k,m,n,nn
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8,allocatable:: Rsh2(:,:)
      
      
!**********************************************************************************************
      !call para_range(1,nelem,nprocs,myrank,istart,iend)
	call para_range_Rffr(nelem,isize,nprocs,myrank,istart,iend)
      ! Grab Rsh out to reduce the cache miss.
      if(allocated(Rsh2)) deallocate (Rsh2)
      allocate(Rsh2(maxnhwdata,iend-istart+1))
      do n=istart,iend
          nn=n-istart+1
          do j=1,maxnhwdata
              Rsh2(j,nn)=Rsh(n,j)
          enddo
      enddo
      do n=istart,iend
      !do n=1,nelem
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2
          
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          nn=n-istart+1
          do i=1,maxnhwdata
              !b(i)=Rsh(n,i)
              b(i)=Rsh2(i,nn)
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
          
*------- Calculate residual Rssr covariance matrix
          do i=1,maxnhwdata
              do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                  j=n*(n-1)/2+nn
                  Rssr(j)=Rssr(j)-wts(i)*Rsh(nn,i)
              enddo
          enddo
          
          ! Avoid multipling error when the integer is too huge.
          kk2=kk+n
          if(Rssr(kk2).lt.0.0) Rssr(kk2)=0.0
          Rssr_dia(n)=Rssr(kk2)
          
          !i=n*(n-1)/2+n
          !if(Rssr(i).lt.0.0) Rssr(i)=0.0
          !Rssr_dia(n)=Rssr(i)
      enddo ! End of n=1,nelem
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
      !call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)
      call SendInfo_r8_Rffr2(nprocs,Rssr,nelem,isize)
      !call SendInfo_r8_Rffr_dia(nprocs,Rssr_dia,nelem,isize)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      ! Bugs in SendInfo_r8_Rffr_dia, need to be fixed. yuli 2018.07.23
      do n=1,nelem
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2+n
          Rssr_dia(n)=Rssr(kk)
          
          !i=n*(n-1)/2+n
          !Rssr_dia(n)=Rssr(i)
      enddo
!**********************************************************************************************
      
	return
	endsubroutine
**************************************************************************
**************************************************************************
!*****successive cokriging estimation
	subroutine SuccCokrig_old(a,Rsh,x,y,nodmat,nelem,nnode,
     c nsolver,hdata,hdatait,isize,Rssr_dia,Rssr,ests,
     c maxnhwdata,sdata,nsdata,L,printmessage,nprocs,myrank,
     & MethodFlag,c,d)
      use sle_dims
	implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,nnode,nsolver,maxnhwdata,nsdata
	integer Nodmat(Nelem,9)
	real*8 Rsh(nelem,maxnhwdata)
	real*8 ests(nelem),x(nnode),y(nnode)
	real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 est,dif,sumhs,tmpp
	real*8 sdata(maxnd,2)
	integer minind,ind,itask
	integer i,j,n,nmd,nn
	real*8 xnc,ync
      integer*8 isize
	real*8 Rssr(isize),Rssr_dia(nelem)
	CHARACTER*128 string
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata),v(maxnhwdata,maxnhwdata)
	real*8 x2(maxnhwdata),wts(maxnhwdata),zv(maxnhwdata)
	integer ipvt(maxnhwdata)
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      
	nmd=maxnhwdata
!**********************************************************************************************
      if(MethodFlag==3) then
          ! Using QR decomposition
          
          ! Constract R matrix
          L(:,:)=a(:,:)
          do i=1,maxnhwdata
              L(i,i)=d(i)
          enddo
          
          call para_range(1,nelem,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nelem
* estimation location cross-covariance vector at this element
              ! Solve krig weighting
              ! Q'*Rfh=d
              ! R*wts=d
              do i=1,maxnhwdata
                  b(i)=Rsh(n,i)
              enddo
              call qrsolv(a,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts)
         
              est=0.
              do i=1,maxnhwdata
                  dif=hdata(i,2)-hdatait(i)
                  ! Update estimated hydraulic properties.
                  ! f^(i) = f^(i-1) + mu(h-h*)
                  est=est+wts(i)*dif ! update K
              enddo  
              ests(n)=ests(n)+est
         
*------- Calculate residual Rssr covariance matrix
              !do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
              !    sumhs=0.
              !    
              !    ! Put Rsh matrix into cache (not RAM) first to reduce 
              !    ! the number of update of cache (cache miss).
              !    do i=1,maxnhwdata
              !        b(i)=Rsh(nn,i)
              !    enddo 
              !    do i=1,maxnhwdata
              !        !sumhs=sumhs+wts(i)*Rsh(nn,i)
              !        sumhs=sumhs+wts(i)*b(i)
              !    enddo
              !    i=n*(n-1)/2+nn
              !    Rssr(i)=Rssr(i)-sumhs
              !enddo
              do i=1,maxnhwdata
                  do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                      j=n*(n-1)/2+nn
                      Rssr(j)=Rssr(j)-wts(i)*Rsh(nn,i)
                  enddo
              enddo
              i=n*(n-1)/2+n
              if(Rssr(i).lt.0.0) Rssr(i)=0.0
              Rssr_dia(n)=Rssr(i)
          enddo ! End of n=1,nelem
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,ests,nelem)
          call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
          call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      elseif(MethodFlag==2) then
          ! Using LU decomposition
          call para_range(1,nelem,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nelem
* estimation location cross-covariance vector at this element
              ! Solve krig weighting
              ! Ld=Rfh
              ! U*wts=d
              do i=1,maxnhwdata
                  b(i)=Rsh(n,i)
              enddo 
              call LUdecomp2(maxnhwdata,L,a,b,wts)
         
              est=0.
              do i=1,maxnhwdata
                  dif=hdata(i,2)-hdatait(i)
                  ! Update estimated hydraulic properties.
                  ! f^(i) = f^(i-1) + mu(h-h*)
                  est=est+wts(i)*dif ! update K
              enddo  
              ests(n)=ests(n)+est
         
*------- Calculate residual Rssr covariance matrix
              !do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
              !    sumhs=0.
              !    
              !    ! Put Rsh matrix into cache (not RAM) first to reduce 
              !    ! the number of update of cache (cache miss).
              !    do i=1,maxnhwdata
              !        b(i)=Rsh(nn,i)
              !    enddo 
              !    do i=1,maxnhwdata
              !        !sumhs=sumhs+wts(i)*Rsh(nn,i)
              !        sumhs=sumhs+wts(i)*b(i)
              !    enddo
              !    i=n*(n-1)/2+nn
              !    Rssr(i)=Rssr(i)-sumhs
              !enddo
              do i=1,maxnhwdata
                  do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                      j=n*(n-1)/2+nn
                      Rssr(j)=Rssr(j)-wts(i)*Rsh(nn,i)
                  enddo
              enddo
              i=n*(n-1)/2+n
              if(Rssr(i).lt.0.0) Rssr(i)=0.0
              Rssr_dia(n)=Rssr(i)
          enddo ! End of n=1,nelem
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,ests,nelem)
          call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
          call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      elseif(MethodFlag==1) then
          ! Solve inverse A one time only, parallel, update Rffr
          
          ! Solve inverse A. Stored in v.
          ! Using partial-pivoting Gaussian elimination
          !CALL MIGS_para(A,maxnhwdata,v,ipvt,nprocs,myrank)
          ! Using LU decomposition
          !CALL inverse(a,v,maxnhwdata,nprocs,myrank)
          v(:,:)=a(:,:)
          
          call para_range(1,nelem,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nelem
* estimation location cross-covariance vector at this element
              ! Solve krig weighting wts=inverse(Rhh)*Rfh
              do i=1,maxnhwdata
                  wts(i)=0
                  do j=1,maxnhwdata
                      wts(i)=wts(i)+v(i,j)*Rsh(n,j)
                  enddo
              enddo
         
              est=0.
              do i=1,maxnhwdata
                  dif=hdata(i,2)-hdatait(i)
                  ! Update estimated hydraulic properties.
                  ! f^(i) = f^(i-1) + mu(h-h*)
                  est=est+wts(i)*dif ! update K
              enddo  
              ests(n)=ests(n)+est
         
*------- Calculate residual Rssr covariance matrix
              do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
                  sumhs=0.
                  do i=1,maxnhwdata
                      sumhs=sumhs+wts(i)*Rsh(nn,i)
                  enddo
                  Rssr(n*(n-1)/2+nn)=Rssr(n*(n-1)/2+nn)-sumhs
              enddo
              i=n*(n-1)/2+n
              if(Rssr(i).lt.0.0) Rssr(i)=0.0
              Rssr_dia(n)=Rssr(i)
          enddo ! End of n=1,nelem
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,ests,nelem)
          call SendInfo_r8_Rffr(nprocs,Rssr,nelem,isize)
          call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
!**********************************************************************************************
      else
          ! Solve inverse A multiple times, no parallel, update Rffr
             ! SVD Rhh using dsvdcmp() without zeroing small singular values.
             !    Rhh=UWV'=a(zv)v'
      if(nsolver.eq.2)call dsvdcmp(a,maxnhwdata,maxnhwdata,nmd,nmd,zv,v)  ! nmd=maxnhwdata
      minind =9999999
* cokrig an estimate for each element
      do n=1,nelem
* estimation location cross-covariance vector at this element
         do i=1,maxnhwdata
               b(i)=Rsh(n,i)                               ! pressure head, Rfh
         enddo   
         if(nsolver.eq.2)then
             ! SVD Rhh using dsvdcmp()
             !    Rhh=UWV'=a(zv)v'
             ! Backsubstitution using dsvbksb()
             !    Ax=B, A=Rhh
             !    x=inv(UWV')B
             !     =V(inv(W))U'B
             !     =V(dia(1/W))U'B
            call dsvbksb(a,zv,v,maxnhwdata,maxnhwdata,nmd,nmd,b,x2)        !a(maxnhwdata,maxnhwdata),b(maxnhwdata),v(maxnhwdata,maxnhwdata)
            est=0.                                                    !zv(maxnhwdata),x2(maxnhwdata),wts(maxnhwdata)
            do i=1,maxnhwdata
               dif=hdata(i,2)-hdatait(i)
               ! Update estimated hydraulic properties.
               ! f^(i) = f^(i-1) + mu(h-h*)
               est=est+x2(i)*dif                                       !update K
               wts(i)=x2(i)                                            !Wjo
            enddo
         elseif(nsolver.eq.1) then
             ! SVD Rhh using dsvdcmp()
             !    Rhh=UWV'=a(zv)v'
             ! LU decomposition using dgefs()
             !    PU=lu
             !    luX=PB
            itask=n
            call dgefs(a,nmd,maxnhwdata,b,itask,ind,zv,ipvt)
            if(ind.lt.minind) minind=ind
            est=0
            do i=1,maxnhwdata
               dif=hdata(i,2)-hdatait(i)
               est=est+b(i)*dif
               wts(i)=b(i) !wts: krig weight
            enddo
         else
          call printmessage('check sle.con nsolver, should be 1 or 2')
            return
         endif   
         ests(n)=ests(n)+est
	!if( est>7.0) then
	!continue
	!endif
         
*------- Calculate residual Rssr covariance matrix
         do nn=1,n ! only terms left to diagnoal are calculated because of symmetry. 
            sumhs=0.
            do i=1,maxnhwdata
                  tmpp=wts(i)*Rsh(nn,i)
                  sumhs=sumhs+tmpp
            enddo                           !maxnhwdata
            Rssr(n*(n-1)/2+nn)=Rssr(n*(n-1)/2+nn)-sumhs
            if(n.eq.nn .and. Rssr(n*(n-1)/2+nn).lt.0.0) then
              Rssr(n*(n+1)/2)=0.0 
            endif
         enddo   
      enddo ! End of n=1,nelem
      if(nsolver.eq.1) then
		WRITE (string,*) 'cokrig2 f solution significant digits',minind
	CALL PRINTMESSAGE(string)  
      endif
      endif ! End of if (MethodFlag==1) then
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
	endsubroutine SuccCokrig_old
**************************************************************************
**************************************************************************
!*****successive cokriging estimation
	subroutine SuccCokrig_fft(Rhh,Rsh,x,y,nodmat,nelem,nnode,
     c nsolver,hdata,hdatait,Rssr_dia,Rssr_fft,ncompfft,
     c ests,maxnhwdata,sdata,nsdata,printmessage,nprocs,myrank)
      use sle_dims
	implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nelem,nnode,nsolver,maxnhwdata,nsdata
	integer Nodmat(Nelem,9)
	real*8 Rhh(maxnhwdata,maxnhwdata),Rsh(nelem,maxnhwdata)
	real*8 ests(nelem),x(nnode),y(nnode)
	real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 est,dif,sumhs,tmpp
	real*8 sdata(maxnd,2)
	integer minind,ind,itask
	integer i,j,n,nmd,nn
	real*8 xnc,ync
	CHARACTER*128 string
	real*8 a(maxnhwdata,maxnhwdata),b(maxnhwdata),v(maxnhwdata,maxnhwdata)
	real*8 x2(maxnhwdata),wts(maxnhwdata),zv(maxnhwdata)
	integer ipvt(maxnhwdata)
      
      ! Rffr fft compression
      integer ncompfft
      real*8 Rssr_tmp(nelem),Rssr_fft(ncompfft,3,nelem),
     & Rssr_spec(ncompfft,3)
	real*8 Rssr_dia(nelem)
      
      
	nmd=maxnhwdata
	
!*****a(i,j):left hand side matrix
	do i=1,maxnhwdata
		do j=1,maxnhwdata
			a(i,j)=Rhh(i,j)
		enddo
      enddo
      
!**********************************************************************************************
          ! Solve inverse A one time only, parallel, update Rffr
          
          ! Solve inverse A. Stored in v.
          !CALL MIGS_para(A,maxnhwdata,v,ipvt,nprocs,myrank)
          !CALL inverse(a,v,maxnhwdata,nprocs,myrank)
          v(:,:)=a(:,:)
          
          open(10,file='Rffr.dat')
          call para_range(1,nelem,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nelem
* estimation location cross-covariance vector at this element
              ! Solve krig weighting wts=inverse(Rhh)*Rfh
              do i=1,maxnhwdata
                  wts(i)=0
                  do j=1,maxnhwdata
                      wts(i)=wts(i)+v(i,j)*Rsh(n,j)
                  enddo
              enddo
         
              est=0.
              do i=1,maxnhwdata
                  dif=hdata(i,2)-hdatait(i)
                  ! Update estimated hydraulic properties.
                  ! f^(i) = f^(i-1) + mu(h-h*)
                  est=est+wts(i)*dif ! update K
              enddo  
              ests(n)=ests(n)+est
         
*------- Calculate residual Rssr covariance matrix
              ! Decompression
              Rssr_spec(:,:)=Rssr_fft(:,:,n)
              call fft(Rssr_tmp,nelem,-1,Rssr_spec,ncompfft)
              
              do nn=1,nelem
                  sumhs=0.
                  do i=1,maxnhwdata
                      sumhs=sumhs+wts(i)*Rsh(nn,i)
                  enddo
                  
                  Rssr_tmp(nn)=Rssr_tmp(nn)-sumhs
              enddo
              if(Rssr_tmp(n).lt.0.0) Rssr_tmp(n)=0.0
              Rssr_dia(n)=Rssr_tmp(n)
              
              write(10,'(<nelem>(1xf10.6))') (Rssr_tmp(nn),nn=1,nelem)
              
              ! Compression
              call fft(Rssr_tmp,nelem,1,Rssr_spec,ncompfft)
              Rssr_fft(:,:,n)=Rssr_spec(:,:)
          enddo ! End of n=1,nelem
          close(10)
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,ests,nelem)
          call SendInfo_r8_Rffr_fft(nprocs,Rssr_fft,nelem,ncompfft)
          call SendInfo_r8_estf(nprocs,Rssr_dia,nelem)    	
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
	endsubroutine SuccCokrig_fft
**************************************************************************
**************************************************************************
!     solve the inverse of a(n,n),the inverse is stored in X
!     added by Yuanyuan Zha, 2014/08/12
      SUBROUTINE MIGS_para(A,N,X,INDX,nprocs,myrank)
      implicit none
	include 'mpif.h'
C	
C Subroutine to invert matrix A(N,N) with the inverse stored
C in X(N,N) in the output.
      real*8  A(N,N),X(N,N),B(N,N)
	integer INDX(N)
      
      integer i,j,k,n

      integer istart,iend,IERR,nprocs,myrank

      DO j = 1, N
        DO i = 1, N
          B(I,J) = 0.0
        enddo
      enddo
      
      DO I = 1, N
          B(I,I) = 1.0
      enddo
C
      CALL ELGS(A,N,INDX)
C
      DO     100 I = 1, N-1
        DO    90 J = I+1, N
          DO  80 K = 1, N
            B(INDX(J),K) = B(INDX(J),K)
     *                    -A(INDX(J),I)*B(INDX(I),K)
   80     CONTINUE
   90   CONTINUE
  100 CONTINUE
C
      ! Test the below how many nelem should parallel uses will have the better computational efficiency. !!! yu-li !!!
      call para_range(1,N,nprocs,myrank,istart,iend)
      do 200 i=istart,iend
      !DO     200 I = 1, N
        X(N,I) = B(INDX(N),I)/A(INDX(N),N)
        DO   190 J = N-1, 1, -1
          X(J,I) = B(INDX(J),I)
          DO 180 K = J+1, N
            X(J,I) = X(J,I)-A(INDX(J),K)*X(K,I)
  180     CONTINUE
          X(J,I) =  X(J,I)/A(INDX(J),J)
  190   CONTINUE
  200 CONTINUE
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,X,N,N,N)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
C
      RETURN
      END
**************************************************************************
**************************************************************************
      SUBROUTINE ELGS(A,N,INDX)
C
C Subroutine to perform the partial-pivoting Gaussian elimination.
C A(N,N) is the original matrix in the input and transformed
C matrix plus the pivoting element ratios below the diagonal in
C the output.  INDX(N) records the pivoting order.
	real*8  A(N,N),C(N)
	integer INDX(N)
	REAL*8 C1
C Initialize the index
C
      DO     50    I = 1, N
        INDX(I) = I
   50 CONTINUE
C
C Find the rescaling factors, one from each row
C
        DO     100   I = 1, N
          C1= 0.0
          DO    90   J = 1, N
            C1 = DMAX1(C1,DABS(A(I,J)))
   90     CONTINUE
          C(I) = C1
  100   CONTINUE
C
C Search the pivoting (largest) element from each column
C
      DO     200   J = 1, N-1
        PI1 = 0.0
        DO   150   I = J, N
          PI = DABS(A(INDX(I),J))/C(INDX(I))
          IF (PI.GT.PI1) THEN
            PI1 = PI
            K   = I
          ELSE
          ENDIF
  150   CONTINUE
C
C Interchange the rows via INDX(N) to record pivoting order
C
        ITMP    = INDX(J)
        INDX(J) = INDX(K)
        INDX(K) = ITMP
        DO   170   I = J+1, N
          PJ  = A(INDX(I),J)/A(INDX(J),J)
C
C Record pivoting ratios below the diagonal
C
          A(INDX(I),J) = PJ
C
C Modify other elements accordingly
C
          DO 160   K = J+1, N
            A(INDX(I),K) = A(INDX(I),K)-PJ*A(INDX(J),K)
  160     CONTINUE
  170   CONTINUE
  200 CONTINUE
C
      RETURN
      END
**************************************************************************
**************************************************************************
      subroutine inverse(a,c,n,nprocs,myrank)
      !============================================================
      ! Inverse matrix
      ! Method: Based on Doolittle LU factorization for Ax=b
      ! Alex G. December 2009
      !-----------------------------------------------------------
      ! input ...
      ! a(n,n) - array of coefficients for matrix A
      ! n      - dimension
      ! output ...
      ! c(n,n) - inverse matrix of A
      ! comments ...
      ! the original matrix a(n,n) will be destroyed 
      ! during the calculation
      !===========================================================
      implicit none
	include 'mpif.h'
      
      integer istart,iend,IERR,nprocs,myrank
      
      integer n
      double precision a(n,n), c(n,n)
      double precision L(n,n), U(n,n), b(n), d(n), x(n)
      double precision coeff
      integer i, j, k

      ! step 0: initialization for matrices L and U and b
      ! Fortran 90/95 aloows such operations on matrices
      L=0.0
      U=0.0
      b=0.0

      ! step 1: forward elimination
      do k=1, n-1
         do i=k+1,n
            coeff=a(i,k)/a(k,k)
            L(i,k) = coeff
            do j=k+1,n
             a(i,j) = a(i,j)-coeff*a(k,j)
            end do
         end do
      end do

      ! Step 2: prepare L and U matrices 
      ! L matrix is a matrix of the elimination coefficient
      ! + the diagonal elements are 1.0
      do i=1,n
        L(i,i) = 1.0
      end do
      ! U matrix is the upper triangular part of A
      do j=1,n
        do i=1,j
          U(i,j) = a(i,j)
        end do
      end do

      ! Step 3: compute columns of the inverse matrix C
      call para_range(1,n,nprocs,myrank,istart,iend)
      do k=istart,iend
      !do k=1,n
        b(k)=1.0
      ! Step 3a: Solve Ld=b using the forward substitution
        do i=1,n
          do j=1,i-1
              b(i) = b(i) - L(i,j)*d(j)
          enddo
          d(i) = b(i)/L(i,i)
        enddo
      ! Step 3b: Solve Ux=d using the back substitution
        do i=n,1,-1
          do j=n,i+1,-1
              d(i) = d(i) - U(i,j)*x(j)
          enddo
          x(i) = d(i)/U(i,i)
        enddo
      ! Step 3c: fill the solutions x(n) into column k of C
        do i=1,n
          c(i,k) = x(i)
        end do
        b(k)=0.0
      end do
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,c,N,N,N)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      end subroutine inverse
**************************************************************************
**************************************************************************
      subroutine LUdecomp1(a,n,L,U)
      !===========================================================
      ! Method: Doolittle LU factorization for A matrix
      ! Alex G. December 2009
      !===========================================================
      implicit none
      
      integer n
      real*8 a(n,n),L(n,n),U(n,n),coeff
      integer i,j,k
      

      ! step 0: initialization for matrices L and U and b
      ! Fortran 90/95 aloows such operations on matrices
      L=0.0
      U=0.0

      ! step 1: forward elimination
      do k=1, n-1
         do i=k+1,n
            coeff=a(i,k)/a(k,k)
            L(i,k) = coeff
            do j=k+1,n
             a(i,j) = a(i,j)-coeff*a(k,j)
            enddo
         enddo
      enddo

      ! Step 2: prepare L and U matrices 
      ! L matrix is a matrix of the elimination coefficient
      ! + the diagonal elements are 1.0
      do i=1,n
        L(i,i) = 1.0
      enddo
      ! U matrix is the upper triangular part of A
      do j=1,n
        do i=1,j
          U(i,j) = a(i,j)
        enddo
      enddo
      
      return
      endsubroutine LUdecomp1
      
      subroutine LUdecomp1_1(a,n,L,U,nprocs,myrank)
      !===========================================================
      ! Method: Doolittle LU factorization for A matrix
      ! Alex G. December 2009
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 a(n,n),L(n,n),U(n,n)
      real*8 tmp,tmp2(n),tmp3(n)
      integer i,j,k
      

      ! step 0: initialization for matrices L and U and b
      ! Fortran 90/95 aloows such operations on matrices
      L=0.0
      U=0.0

      ! step 1: forward elimination
      do k=1, n-1
          tmp=a(k,k)
          do i=k+1,n
              L(i,k) = a(i,k)/tmp
              
              do j=k+1,n
                  tmp2(j)=a(k,j)
                  tmp3(j)=a(i,j)
              enddo
              do j=k+1,n
                  !a(i,j) = a(i,j)-L(i,k)*a(k,j)
                  tmp3(j) = tmp3(j)-L(i,k)*tmp2(j)
              enddo
              do j=k+1,n
                  a(i,j) = tmp3(j)
              enddo
          enddo
      enddo

      ! Step 2: prepare L and U matrices 
      ! L matrix is a matrix of the elimination coefficient
      ! + the diagonal elements are 1.0
      do i=1,n
        L(i,i) = 1.0
      enddo
      ! U matrix is the upper triangular part of A
      do j=1,n
        do i=1,j
          U(i,j) = a(i,j)
        enddo
      enddo
      
      return
      endsubroutine LUdecomp1_1
      
      subroutine LUdecomp1_2(a,n,L,U,nprocs,myrank)
      !===========================================================
      ! Method: Partial pivoting Doolittle LU factorization for A matrix
      ! Alex G. December 2009
      ! Modified by Yu-Li 2017.07.27
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 a(n,n),L(n,n),U(n,n),P(n,n)
      real*8 tmp,tmp2(n),tmp3(n)
      integer i,j,k
      
      ! Pivote
      integer m
      real*8 bigval
      

      ! step 0: initialization for matrices L and U and b
      ! Fortran 90/95 aloows such operations on matrices
      ! Permutation martix
      P=0.0
      do i=1,n
          P(i,i)=1
      enddo
      L=P
      U=a

      ! step 1: forward elimination
      do k=1,n-1
          ! Partial Pivote
          bigval=-1
          do j=k,n
              tmp=abs(U(j,k))
              if(tmp>bigval) then
                  bigval=tmp
                  m=j
              endif
          enddo
          if(m/=k) then
              ! interchange rows m and k in U
              do j=1,n
                  tmp=U(k,j)
                  U(k,j)=U(m,j)
                  U(m,j)=tmp
              enddo
              
              ! interchange rows m and k in P
              do j=1,n
                  tmp=P(k,j)
                  P(k,j)=P(m,j)
                  P(m,j)=tmp
              enddo
              if(k>=2) then
                  do j=1,k-1
                      tmp=L(k,j)
                      L(k,j)=L(m,j)
                      L(m,j)=tmp
                  enddo
              endif
          endif
          
          ! Step 2: prepare L and U matrices
          ! The diagonal elements of L are 1.0
          tmp=U(k,k)
          do i=k+1,n
              L(i,k) = U(i,k)/tmp
              
              do j=1,n
                  tmp2(j)=U(k,j)
                  tmp3(j)=U(i,j)
              enddo
              do j=1,n
                  tmp3(j) = tmp3(j)-L(i,k)*tmp2(j)
              enddo
              do j=1,n
                  U(i,j)=tmp3(j)
              enddo
          enddo
      enddo

      
      return
      endsubroutine LUdecomp1_2
      
      subroutine LUdecomp2(n,L,U,b,x)
      !===========================================================
      ! Method: Solve AX=B using LU decomposition
      ! A=LU
      ! Ld=B
      ! UX=d
      ! Yu-Li 2017.05.02
      !===========================================================
      implicit none
      
      integer n
      real*8 L(n,n),U(n,n),b(n),d(n),x(n)
      integer i,j
      
      
      ! Step 3a: Solve Ld=b using the forward substitution
      do i=1,n
          do j=1,i-1
              !b(i) = b(i) - L(i,j)*d(j)
              b(i) = b(i) - U(j,i)*d(j)   ! If Cholesky, L=U'. Save cache miss.
          enddo
          !d(i) = b(i)/L(i,i)
          d(i) = b(i)/U(i,i)   ! If Cholesky, L=U'. Save cache miss.
      enddo
      
      ! Step 3b: Solve Ux=d using the back substitution
      do i=n,1,-1
          do j=n,i+1,-1
              !d(i) = d(i) - U(i,j)*x(j)
              d(i) = d(i) - L(j,i)*x(j)   ! If Cholesky, L=U'. Save cache miss.
          enddo
          !x(i) = d(i)/U(i,i)
          x(i) = d(i)/L(i,i)   ! If Cholesky, L=U'. Save cache miss.
      enddo
      
      return
      endsubroutine LUdecomp2
      
      subroutine LUdecomp3(n,U,d,x)
      !===========================================================
      ! Method: Solve AX=B using LU decomposition
      ! A=LU
      ! Ld=B
      ! UX=d
      ! Yu-Li 2017.05.02
      !===========================================================
      implicit none
      
      integer n
      real*8 U(n,n),d(n),x(n)
      integer i,j
      
      
      ! Step 3b: Solve Ux=d using the back substitution
      do i=n,1,-1
          do j=n,i+1,-1
              d(i) = d(i) - U(i,j)*x(j)
          enddo
          x(i) = d(i)/U(i,i)
      enddo
      
      return
      endsubroutine LUdecomp3
**************************************************************************
**************************************************************************
      subroutine CholeskyU(a,c,n,nprocs,myrank)
      !===========================================================
      ! Method: Cholesky LU factorization for A matrix
      ! A should be a Hermitian, positive-definite matrix.
      ! A=L*U=L*L'=U'*U   ' indicates transpose
      ! Yu-Li 2017.05.14
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 c(n,n),d(n),x(n)
      real*8 a(n,n),b(n),L(n,n),U(n,n)
      integer i,j,k
      

      ! step 1: prepare matrix U
      U=0.0
      do i=1,n
          U(i,i)=A(i,i)
          do k=1,i-1
              U(i,i)=U(i,i)-U(k,i)**2
          enddo
          U(i,i)=sqrt(U(i,i))
          
          do j=i+1,n
              U(i,j)=A(i,j)
              do k=1,i-1
                  U(i,j)=U(i,j)-U(k,i)*U(k,j)
              enddo
              U(i,j)=U(i,j)/U(i,i)
          enddo
      enddo 
      
      ! step 2: prepare matrix L
      L=0.0
      do i=1,n
          do j=1,i
              L(i,j)=U(j,i)
          enddo
      enddo
      
      ! Step 3: compute columns of the inverse matrix C
      b=0.0
      call para_range(1,n,nprocs,myrank,istart,iend)
      do k=istart,iend
      !do k=1,n
        b(k)=1.0
      ! Step 3a: Solve Ld=b using the forward substitution
        do i=1,n
          do j=1,i-1
              b(i) = b(i) - L(i,j)*d(j)
          enddo
          d(i) = b(i)/L(i,i)
        enddo
      ! Step 3b: Solve Ux=d using the back substitution
        do i=n,1,-1
          do j=n,i+1,-1
              d(i) = d(i) - U(i,j)*x(j)
          enddo
          x(i) = d(i)/U(i,i)
        enddo
      ! Step 3c: fill the solutions x(n) into column k of C
        do i=1,n
          c(i,k) = x(i)
        end do
        b(k)=0.0
      end do
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,c,N,N,N)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine CholeskyU
**************************************************************************
**************************************************************************
      subroutine CholeskyL_para(a,c,n,nprocs,myrank)
      !===========================================================
      ! Method: Cholesky LU factorization for A matrix
      ! A should be a Hermitian, positive-definite matrix.
      ! A=L*U=L*L'=U'*U   ' indicates transpose
      ! Yu-Li 2017.05.14
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 c(n,n),d(n),x(n)
      real*8 a(n,n),b(n),L(n,n),U(n,n)
      integer i,j,k
      

      ! step 1: prepare matrix L
      L=0.0
      do i=1,n
          L(i,i)=a(i,i)
          do k=i-1,1,-1
              L(i,i)=L(i,i)-L(i,k)**2
          enddo
          !if(L(i,i).le.0.)pause !’choldc failed’ a, with rounding errors, is not positive definite.
          L(i,i)=sqrt(L(i,i))
          
          call para_range(i+1,n,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=i+1,n
              L(j,i)=a(j,i)
              do k=i-1,1,-1
                  L(j,i)=L(j,i)-L(i,k)*L(j,k)
              enddo
              L(j,i)=L(j,i)/L(i,i)
          enddo
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_LU(nprocs,L,n,i,i+1,n) 
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      ! step 2: prepare matrix U
      U=0.0
      do j=1,n
          do i=1,j
              U(i,j)=L(j,i)
          enddo
      enddo
      
      ! Step 3: compute columns of the inverse matrix C
      b=0.0
      call para_range(1,n,nprocs,myrank,istart,iend)
      do k=istart,iend
      !do k=1,n
        b(k)=1.0
      ! Step 3a: Solve Ld=b using the forward substitution
        do i=1,n
          do j=1,i-1
              b(i) = b(i) - L(i,j)*d(j)
          enddo
          d(i) = b(i)/L(i,i)
        enddo
      ! Step 3b: Solve Ux=d using the back substitution
        do i=n,1,-1
          do j=n,i+1,-1
              d(i) = d(i) - U(i,j)*x(j)
          enddo
          x(i) = d(i)/U(i,i)
        enddo
      ! Step 3c: fill the solutions x(n) into column k of C
        do i=1,n
          c(i,k) = x(i)
        end do
        b(k)=0.0
      end do
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,c,N,N,N)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      return
      endsubroutine CholeskyL_para
**************************************************************************
**************************************************************************
      subroutine CholeskyL_para2(a,n,L,U,nprocs,myrank)
      use sle_solver
      !===========================================================
      ! Method: Cholesky LU factorization for A matrix
      ! A should be a Hermitian, positive-definite matrix.
      ! A=L*U=L*L'=U'*U   ' indicates transpose
      ! 
      ! Yu-Li 2017.05.14
      ! 
      !
      ! Rhh will always be a Hermitian matrix.
      ! Rhh may not be a positive-definite matrix.
      ! 
      ! Speed of calculating kriging weighting wts, Rhh*wts=Rfh, AX=B
      ! from fast to slow
      ! with parallel
      !   CholeskyL_para2(), LUdecomp2(): Cholesky LU decomp
      !       ! Solve L using CholeskyL()
      !       ! Solve Ld=b using the forward substitution in LUdecomp2()
      !       ! Solve Ux=d using the back substitution in LUdecomp2()
      !   CholeskyL_para(): Cholesky LU decomp
      !       ! Solve inv(A) from L
      !   inverse(): Doolittle LU decomposition without pivoting
      !       ! Solve inv(A) from L and U
      !   MIGS_para(): partial-pivoting Gaussian elimination
      !       ! Solve inv(A) from L and U
      !   
      ! without parallel
      !   CholeskyL(), LUdecomp2(): Cholesky LU decomp
      !       ! Solve L using CholeskyL()
      !       ! Solve Ld=b using the forward substitution in LUdecomp2()
      !       ! Solve Ux=d using the back substitution in LUdecomp2()
      !   LUdecomp1(), LUdecomp2(): Doolittle LU decomposition
      !       ! Solve L and U using LUdecomp1()
      !       ! A=LU
      !       ! Ld=B
      !       ! UX=d
      !       ! Solve Ld=b using the forward substitution in LUdecomp2()
      !       ! Solve Ux=d using the back substitution in LUdecomp2()
      !   LUdecomp1_2(): partial-pivoting Doolittle LU decomposition
      !       ! Solve L and U using LUdecomp1_2()
      !       ! PA=LU
      !       ! Ld=PB
      !       ! UX=d
      !       ! Solve Ld=Pb using the forward substitution in LUdecomp2()
      !       ! Solve Ux=d using the back substitution in LUdecomp2()
      !   inverse(): Doolittle LU decomposition without pivoting
      !       ! Solve inv(A) from L and U
      !   MIGS(): partial-pivoting Gaussian elimination
      !       ! Solve inv(A) from L and U
      !   dsvdcmp(), dsvbksb(): Singular Value Decomposition
      !       ! SVD Rhh using dsvdcmp()
      !       !    Rhh=UWV'=a(zv)v'
      !       ! Backsubstitution using dsvbksb()
      !       !    Ax=B, A=Rhh
      !       !    x=inv(UWV')B
      !       !     =V(inv(W))U'B
      !       !     =V(dia(1/W))U'B
      !   dgefs(): partial-pivoting Gaussian elimination
      !       !    PU=lu
      !       !    luX=PB
      !   
      ! See 別再算逆矩陣了
      ! https://ccjou.wordpress.com/2014/06/19/%E5%88%A5%E5%86%8D%E7%AE%97%E9%80%86%E7%9F%A9%E9%99%A3%E4%BA%86/
      ! Yu-Li 2017.05.20
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 a(n,n),L(n,n),U(n,n)
      integer i,j,k
      real*8 tmp1(n),tmp2(n)
      integer mkl_info
      
      
      ! step 1: prepare matrix L
      if(use_mkl()) then
          call chol_mkl(a,n,L,mkl_info)
          if(mkl_info==0) then
              call chol_store_u(U,n,L)
              return
          endif
      endif
      L=0.0
      do i=1,n
          L(i,i)=a(i,i)
          do k=i-1,1,-1
              L(i,i)=L(i,i)-L(i,k)**2
          enddo
          ! Check whether A is a positive definite matrix.
          ! Pivot should be positive
          if(L(i,i) .le. 0.) then
              ! Using Doolittle LU decomposition
              if(myrank==0) then
      write(*,*) 'Cannot use Cholesky LU decomposition because ',
     & 'Rhh is not a positive-definite matrix.'
      write(*,*) 'Use Doolittle LU decomposition instead.'
              endif
              call LUdecomp1_1(a,n,L,U,nprocs,myrank)
              return
          endif
          
          L(i,i)=sqrt(L(i,i))
          
          do k=i-1,1,-1
              tmp1(k)=L(i,k)
          enddo
          
          call para_range(i+1,n,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=i+1,n
              L(j,i)=a(j,i)
              
              do k=i-1,1,-1
                  tmp2(k)=L(j,k)
              enddo
              
              do k=i-1,1,-1
                  !L(j,i)=L(j,i)-L(i,k)*L(j,k)
                  L(j,i)=L(j,i)-tmp1(k)*tmp2(k)
              enddo
              L(j,i)=L(j,i)/L(i,i)
          enddo
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_LU(nprocs,L,n,i,i+1,n) 
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      ! step 2: prepare matrix U
      U=0.0
      do j=1,n
          do i=1,j
              U(i,j)=L(j,i)
          enddo
      enddo
      
      return
      endsubroutine CholeskyL_para2
**************************************************************************
**************************************************************************
      subroutine CholeskyL_para3(a,n,L,nprocs,myrank,MethodFlag)
      use sle_solver
      !===========================================================
      ! Method: Cholesky LU factorization for A matrix
      ! A should be a Hermitian, positive-definite matrix.
      ! A=L*U=L*L'=U'*U   ' indicates transpose
      ! 
      ! Store U in A matrix.
      ! Yu-Li 2017.05.14
      !===========================================================
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer n
      real*8 a(n,n),L(n,n)
      integer i,j,k
      real*8 tmp1(n),tmp2(n)
      integer mkl_info
      
      ! Check whether A is a positive definite matrix.
      integer MethodFlag
      
      
      ! step 1: prepare matrix L
      ! MKL; on failure (not positive definite, or NaN) fall through to the
      ! legacy code so the outcome is unchanged.
      if(use_mkl()) then
          call chol_mkl(a,n,L,mkl_info)
          if(mkl_info==0) then
              call chol_store_u(a,n,L)
              return
          endif
      endif
      L=0.0
      do i=1,n
          L(i,i)=a(i,i)
          do k=i-1,1,-1
              L(i,i)=L(i,i)-L(i,k)**2
          enddo
          ! Check whether A is a positive definite matrix.
          ! Pivot should be positive
          if(L(i,i) .le. 0.) then
              if(myrank==0) 
     & write(*,*) 'Cannot use Cholesky LU decomposition because ',
     & 'Rhh is not a positive-definite matrix.'
              ! Using QR decomposition
              if(myrank==0) 
     & write(*,*) 'Use QR decomposition.'
              MethodFlag=3
              return
          endif
          
          L(i,i)=sqrt(L(i,i))
          
          do k=i-1,1,-1
              tmp1(k)=L(i,k)
          enddo
          
          call para_range(i+1,n,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=i+1,n
              L(j,i)=a(j,i)
              
              do k=i-1,1,-1
                  tmp2(k)=L(j,k)
              enddo
              
              do k=i-1,1,-1
                  !L(j,i)=L(j,i)-L(i,k)*L(j,k)
                  L(j,i)=L(j,i)-tmp1(k)*tmp2(k)
              enddo
              L(j,i)=L(j,i)/L(i,i)
          enddo
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_LU(nprocs,L,n,i,i+1,n) 
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      ! step 2: prepare matrix U
      a=0.0
      do j=1,n
          do i=1,j
              a(i,j)=L(j,i)
          enddo
      enddo
      
      return
      endsubroutine CholeskyL_para3
**************************************************************************
**************************************************************************
      subroutine CholeskyL(a,n,L,MethodFlag)
      use sle_solver
      !===========================================================
      ! Method: Cholesky LU factorization for A matrix
      ! A should be a Hermitian, positive-definite matrix.
      ! A=L*U=L*L'=U'*U   ' indicates transpose
      ! 
      ! Store U in A matrix.
      ! Yu-Li 2017.05.14
      !===========================================================
      implicit none
      
      ! MPI
      !include 'mpif.h'
      !integer nprocs,myrank,ierr
      !integer istart,iend
      
      integer n
      real*8 a(n,n),L(n,n)
      integer i,j,k
      real*8 tmp1(n),tmp2(n)
      integer mkl_info
      
      ! Check whether A is a positive definite matrix.
      integer MethodFlag
      
      
      ! step 1: prepare matrix L
      ! MKL; on failure (not positive definite, or NaN) fall through to the
      ! legacy code so the outcome is unchanged.
      if(use_mkl()) then
          call chol_mkl(a,n,L,mkl_info)
          if(mkl_info==0) then
              call chol_store_u(a,n,L)
              return
          endif
      endif
      L=0.0
      do i=1,n
          L(i,i)=a(i,i)
          do k=i-1,1,-1
              L(i,i)=L(i,i)-L(i,k)**2
          enddo
          ! Check whether A is a positive definite matrix.
          ! Pivot should be positive
          if(L(i,i) .le. 0.) then
    !          if(myrank==0) 
    ! & write(*,*) 'Cannot use Cholesky LU decomposition because ',
    ! & 'Rhh is not a positive-definite matrix.'
    !          ! Using QR decomposition
    !          if(myrank==0) 
    ! & write(*,*) 'Use QR decomposition.'
              MethodFlag=3
              return
          endif
          
          L(i,i)=sqrt(L(i,i))
          
          do k=i-1,1,-1
              tmp1(k)=L(i,k)
          enddo
          
          !call para_range(i+1,n,nprocs,myrank,istart,iend)
          !do j=istart,iend
          do j=i+1,n
              L(j,i)=a(j,i)
              
              do k=i-1,1,-1
                  tmp2(k)=L(j,k)
              enddo
              
              do k=i-1,1,-1
                  !L(j,i)=L(j,i)-L(i,k)*L(j,k)
                  L(j,i)=L(j,i)-tmp1(k)*tmp2(k)
              enddo
              L(j,i)=L(j,i)/L(i,i)
          enddo
          !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          !call SendInfo_r8_LU(nprocs,L,n,i,i+1,n) 
          !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      ! step 2: prepare matrix U
      a=0.0
      do j=1,n
          do i=1,j
              a(i,j)=L(j,i)
          enddo
      enddo
      
      return
      endsubroutine
**************************************************************************
**************************************************************************
      subroutine QRdecomp(a,n,c,d,MethodFlag,nprocs,myrank)
      ! Notice that to producing orthogonality (Q'*Q close to the identity),
      ! Householder is better than Modified Gram-Schmidt.
      ! See Compare Gram-Schmidt and Householder Orthogonalization Algorithms
      ! https://blogs.mathworks.com/cleve/2016/07/25/compare-gram-schmidt-and-householder-orthogonalization-algorithms/
      ! 
      ! Computational cost: (Householder) = 2*(Modified Gram-Schmidt)
      ! See QR分解的數值計算方法比較
      ! https://ccjou.wordpress.com/2011/06/03/qr-%E5%88%86%E8%A7%A3%E7%9A%84%E6%95%B8%E5%80%BC%E8%A8%88%E7%AE%97%E6%96%B9%E6%B3%95%E6%AF%94%E8%BC%83/
      !===========================================================
      ! Method: QR factorization for A matrix by Householder transform
      ! A=Q*R, where Q is diagonal matrix, R is upper triangular U
      ! AX=B
      ! QRX=B
      ! RX=Q'B   ' indicates transpose
      ! Yu-Li 2017.07.20 modified from numerical recipes
      !===========================================================
      !Constructs the QR decomposition of a(1:n,1:n), with physical dimension np. The upper
      !triangular matrix R is returned in the upper triangle of a, except for the diagonal elements
      !of R which are returned in d(1:n). The orthogonal matrix Q is represented as a product of
      !n-1 Householder matrices Q1...Qn-1, where Qj =1-uj*uj/cj. The ith component
      !of uj is zero for i = 1,...,j-1 while the nonzero components are returned in a(i,j) for
      !i = j,...,n. sing returns as true if singularity is encountered during the decomposition,
      !but the decomposition is still completed in this case.
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      INTEGER n,MethodFlag
      REAL*8 a(n,n),c(n),d(n)
      INTEGER i,j,k
      REAL*8 scale,sigma,sum,tau
      
      
      do k=1,n-1
          scale=0.
          do i=k,n
              scale=max(scale,abs(a(i,k)))
          enddo
          if(scale.eq.0.) then ! Singular case.
              c(k)=0.
              d(k)=0.
              MethodFlag=4
              return
          endif
          
          ! Form Qk and Qk*A.
          sum=0.
          do i=k,n
              a(i,k)=a(i,k)/scale
              sum=sum+a(i,k)**2
          enddo
          sigma=sign(sqrt(sum),a(k,k))
          
          d(k)=-scale*sigma
          
          a(k,k)=a(k,k)+sigma
          c(k)=sigma*a(k,k)
	    call para_range(k+1,n,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=k+1,n
              sum=0.
              do i=k,n
                  sum=sum+a(i,k)*a(i,j)
              enddo
              tau=sum/c(k)
              do i=k,n
                  a(i,j)=a(i,j)-tau*a(i,k)
              enddo
          enddo
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_pms2(nprocs,a,n,n,k+1,n)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      d(n)=a(n,n)
      if(d(n)==0) MethodFlag=4
      
      return
      endsubroutine QRdecomp
**************************************************************************
**************************************************************************
      subroutine QRdecomp2(a,n,c,d,MethodFlag)
      ! Notice that to producing orthogonality (Q'*Q close to the identity),
      ! Householder is better than Modified Gram-Schmidt.
      ! See Compare Gram-Schmidt and Householder Orthogonalization Algorithms
      ! https://blogs.mathworks.com/cleve/2016/07/25/compare-gram-schmidt-and-householder-orthogonalization-algorithms/
      ! 
      ! Computational cost: (Householder) = 2*(Modified Gram-Schmidt)
      ! See QR分解的數值計算方法比較
      ! https://ccjou.wordpress.com/2011/06/03/qr-%E5%88%86%E8%A7%A3%E7%9A%84%E6%95%B8%E5%80%BC%E8%A8%88%E7%AE%97%E6%96%B9%E6%B3%95%E6%AF%94%E8%BC%83/
      !===========================================================
      ! Method: QR factorization for A matrix by Householder transform
      ! A=Q*R, where Q is diagonal matrix, R is upper triangular U
      ! AX=B
      ! QRX=B
      ! RX=Q'B   ' indicates transpose
      ! Yu-Li 2017.07.20 modified from numerical recipes
      !===========================================================
      !Constructs the QR decomposition of a(1:n,1:n), with physical dimension np. The upper
      !triangular matrix R is returned in the upper triangle of a, except for the diagonal elements
      !of R which are returned in d(1:n). The orthogonal matrix Q is represented as a product of
      !n-1 Householder matrices Q1...Qn-1, where Qj =1-uj*uj/cj. The ith component
      !of uj is zero for i = 1,...,j-1 while the nonzero components are returned in a(i,j) for
      !i = j,...,n. sing returns as true if singularity is encountered during the decomposition,
      !but the decomposition is still completed in this case.
      implicit none
      
      ! MPI
      !include 'mpif.h'
      !integer nprocs,myrank,ierr
      !integer istart,iend
      
      INTEGER n,MethodFlag
      REAL*8 a(n,n),c(n),d(n)
      INTEGER i,j,k
      REAL*8 scale,sigma,sum,tau
      
      
      do k=1,n-1
          scale=0.
          do i=k,n
              scale=max(scale,abs(a(i,k)))
          enddo
          if(scale.eq.0.) then ! Singular case.
              c(k)=0.
              d(k)=0.
              MethodFlag=4
              return
          endif
          
          ! Form Qk and Qk*A.
          sum=0.
          do i=k,n
              a(i,k)=a(i,k)/scale
              sum=sum+a(i,k)**2
          enddo
          sigma=sign(sqrt(sum),a(k,k))
          
          d(k)=-scale*sigma
          
          a(k,k)=a(k,k)+sigma
          c(k)=sigma*a(k,k)
	    !call para_range(k+1,n,nprocs,myrank,istart,iend)
          !do j=istart,iend
          do j=k+1,n
              sum=0.
              do i=k,n
                  sum=sum+a(i,k)*a(i,j)
              enddo
              tau=sum/c(k)
              do i=k,n
                  a(i,j)=a(i,j)-tau*a(i,k)
              enddo
          enddo
          !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          !call SendInfo_r8_pms2(nprocs,a,n,n,k+1,n)
          !call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      enddo
      
      d(n)=a(n,n)
      if(d(n)==0) MethodFlag=4
      
      return
      endsubroutine
**************************************************************************
**************************************************************************
      SUBROUTINE qrsolv(a,n,c,b)
      !===========================================================
      ! Copied from numerical recipes
      !===========================================================
      implicit none
      
      INTEGER n
      REAL*8 a(n,n),b(n),c(n)
      
      !Solves the set of n linear equations A x = b, where a is a matrix with physical dimension np.
      !a, c, and d are input as the output of the routine qrdcmp and are not modifed. b(1:n)
      !is input as the right-hand side vector, and is overwritten with the solution vector on output.
      INTEGER i,j
      REAL*8 sum,tau
      
      do j=1,n-1 ! Form Q'*b.
          sum=0.
          do i=j,n
              sum=sum+a(i,j)*b(i)
          enddo
          tau=sum/c(j)
          do i=j,n
              b(i)=b(i)-tau*a(i,j)
          enddo
      enddo
      
      return
      endsubroutine qrsolv
!*****************************************************************************************
!*****************************************************************************************
      ! Update h ! yu-li 2018.12.01
      subroutine fourDVar(backcovar,hdata,hdatait,maxnhwdata,Rhhr,
     & Rhhr_dia,esth,
     & nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnhwdata
      real*8 backcovar(maxnhwdata,maxnhwdata),hdata(maxnhwdata,2),
     & hdatait(maxnhwdata),Rhhr(maxnhwdata,maxnhwdata),
     & Rhhr_dia(maxnhwdata),esth(maxnhwdata)
      
      integer i,j,k,m,n
      real*8 wts(maxnhwdata),tmp2(maxnhwdata,maxnhwdata)
      real*8 dif,est,b(maxnhwdata)
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8 weights(maxnhwdata,maxnhwdata)
      
      real*8 bigdif,tmp
      
      
      ! Solve inv Rhh
      ! Using Cholesky LU decomposition
      MethodFlag=2
      call CholeskyL_para3(backcovar,maxnhwdata,L,
     & nprocs,myrank,MethodFlag)
      if(MethodFlag==3) call QRdecomp(backcovar,maxnhwdata,c,d,
     & MethodFlag,nprocs,myrank)
      if(MethodFlag==4) then
          ! Rhh is singular
          if(myrank==0) write(*,*) 'Rhh is singular. Stop'
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          stop
      endif

      if(MethodFlag==3) then
          ! Using QR decomposition
          ! Construct R matrix
          L(:,:)=backcovar(:,:)
          do i=1,maxnhwdata
              L(i,i)=d(i)
          enddo
      endif
      
      !call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !do n=istart,iend
      do n=1,maxnhwdata
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          do i=1,maxnhwdata
              b(i)=Rhhr(i,n)
          enddo 
          if(MethodFlag==2) then
              ! Using LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(maxnhwdata,L,backcovar,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(backcovar,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts)
          endif
          
          est=0.
          ! Update h
          do i=1,maxnhwdata
              dif=hdatait(i)-hdata(i,2)
              est=est+wts(i)*dif
          enddo  
          esth(n)=esth(n)+est
          !hdata(n,2)=hdata(n,2)+est
          weights(:,n)=wts(:)
      enddo ! End of n=1,maxnhwdata
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  call SendInfo_r8_estf(nprocs,esth,maxnhwdata)
    !  call SendInfo_r8_estf(nprocs,hdata(:,2),maxnhwdata)
    !  call SendInfo_r8_pms(nprocs,weights,maxnhwdata,maxnhwdata,
    ! & maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !write(112,'(<maxnhwdata>(2XF16.9))') (hdata(i,2),i=1,maxnhwdata)
      
*------- Calculate residual Rssr covariance matrix
      !call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !do j=istart,iend
      do j=1,maxnhwdata
          do i=1,maxnhwdata
          !do i=j,j
              tmp2(i,j)=0
              do n=1,maxnhwdata
                  tmp2(i,j)=tmp2(i,j)+Rhhr(n,i)*weights(n,j)
                  !backcovar(i,j)=backcovar(i,j)+Rhh(n,i)*weights(n,j) ! This one?
              enddo
          enddo 
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  call SendInfo_r8_pms(nprocs,Rhhr,maxnhwdata,
    ! & maxnhwdata,maxnhwdata)
      !call SendInfo_r8_estf(nprocs,Rhhr_dia,maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      Rhhr(:,:)=Rhhr(:,:)-tmp2(:,:)
      do j=1,maxnhwdata
          if(Rhhr(j,j).lt.0.0) Rhhr(j,j)=0.0
          Rhhr_dia(j)=Rhhr(j,j)  
      enddo
      
      !write(113,'(<maxnhwdata>(2XF16.9))') (Rhhr_dia(i),i=1,maxnhwdata)
      
      
      return
      endsubroutine fourDVar
!*****************************************************************************************
!*****************************************************************************************
      ! Update h ! yu-li 2018.12.01
      subroutine fourDVar2(backcovar,hdata,hdatait,maxnhwdata,Rhhr,
     & MethodFlag,L,c,d,Rhhr_dia,esth,
     & nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnhwdata
      real*8 backcovar(maxnhwdata,maxnhwdata),hdata(maxnhwdata,2),
     & hdatait(maxnhwdata),Rhhr(maxnhwdata,maxnhwdata),
     & Rhhr_dia(maxnhwdata),esth(maxnhwdata)
      
      integer i,j,k,m,n
      real*8 wts(maxnhwdata),tmp2(maxnhwdata,maxnhwdata)
      real*8 dif,est,b(maxnhwdata)
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8 weights(maxnhwdata,maxnhwdata)
      
      real*8 bigdif,tmp
      

      if(MethodFlag==3) then
          ! Using QR decomposition
          ! Construct R matrix
          L(:,:)=backcovar(:,:)
          do i=1,maxnhwdata
              L(i,i)=d(i)
          enddo
      endif
      
      !call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !do n=istart,iend
      do n=1,maxnhwdata
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          do i=1,maxnhwdata
              b(i)=Rhhr(i,n)
          enddo 
          if(MethodFlag==2) then
              ! Using LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(maxnhwdata,L,backcovar,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(backcovar,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts)
          endif
          
          est=0.
          ! Update h
          do i=1,maxnhwdata
              dif=hdatait(i)-hdata(i,2)
              est=est+wts(i)*dif
          enddo  
          esth(n)=esth(n)+est
          !hdata(n,2)=hdata(n,2)+est
          weights(:,n)=wts(:)
      enddo ! End of n=1,maxnhwdata
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  call SendInfo_r8_estf(nprocs,esth,maxnhwdata)
    !  call SendInfo_r8_estf(nprocs,hdata(:,2),maxnhwdata)
    !  call SendInfo_r8_pms(nprocs,weights,maxnhwdata,maxnhwdata,
    ! & maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !write(112,'(<maxnhwdata>(2XF16.9))') (hdata(i,2),i=1,maxnhwdata)
      
*------- Calculate residual Rssr covariance matrix
      !call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !do j=istart,iend
      do j=1,maxnhwdata
          do i=1,maxnhwdata
          !do i=j,j
              tmp2(i,j)=0
              do n=1,maxnhwdata
                  tmp2(i,j)=tmp2(i,j)+Rhhr(n,i)*weights(n,j)
                  !tmp2(i,j)=tmp2(i,j)+Rhh(n,i)*weights(n,j) ! This one?
              enddo
          enddo 
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  call SendInfo_r8_pms(nprocs,Rhhr,maxnhwdata,
    ! & maxnhwdata,maxnhwdata)
      !call SendInfo_r8_estf(nprocs,Rhhr_dia,maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      Rhhr(:,:)=Rhhr(:,:)-tmp2(:,:)
      do j=1,maxnhwdata
          if(Rhhr(j,j).lt.0.0) Rhhr(j,j)=0.0
          Rhhr_dia(j)=Rhhr(j,j)  
      enddo
      
      !write(113,'(<maxnhwdata>(2XF16.9))') (Rhhr_dia(i),i=1,maxnhwdata)
      
      
      return
      endsubroutine fourDVar2
!*****************************************************************************************
!*****************************************************************************************
      ! Update h ! yu-li 2018.12.01
      subroutine fourDVar3(Rhh,hdata,hdatait,maxnhwdata,Rhhr,werr,
     & Rhhr_dia,esth,
     & nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnhwdata
      real*8 Rhh(maxnhwdata,maxnhwdata),hdata(maxnhwdata,2),
     & hdatait(maxnhwdata),Rhhr(maxnhwdata,maxnhwdata),
     & Rhhr_dia(maxnhwdata),esth(maxnhwdata)
      
      integer i,j,k,m,n
      real*8 wts(maxnhwdata),backcovar(maxnhwdata,maxnhwdata)
      real*8 dif,est,b(maxnhwdata)
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(maxnhwdata,maxnhwdata)
      
      ! QR decomposition
      real*8 c(maxnhwdata),d(maxnhwdata)
      
      real*8 weights(maxnhwdata,maxnhwdata)
      
      real*8 bigdif,werr,tmp
      
      !Add stabilizer on the diagonal term
      backcovar(:,:)=Rhh(:,:)
      bigdif=0 ! Max. head variance (head uncertainty).
      do i=1,maxnhwdata
          if(Rhh(i,i).gt.bigdif) bigdif=Rhh(i,i)
      enddo
      tmp=werr*bigdif
      do i=1,maxnhwdata
          backcovar(i,i)=backcovar(i,i)*(1+werr)+tmp ! levenberg marquardt algorithm
      enddo
      backcovar(:,:)=backcovar(:,:)+Rhhr(:,:)
      
      ! Solve inv Rhh
      ! Using Cholesky LU decomposition
      MethodFlag=2
      call CholeskyL_para3(backcovar,maxnhwdata,L,
     & nprocs,myrank,MethodFlag)
      if(MethodFlag==3) call QRdecomp(backcovar,maxnhwdata,c,d,
     & MethodFlag,nprocs,myrank)
      if(MethodFlag==4) then
          ! Rhh is singular
          if(myrank==0) write(*,*) 'Rhh is singular. Stop'
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          stop
      endif

      if(MethodFlag==3) then
          ! Using QR decomposition
          ! Construct R matrix
          L(:,:)=backcovar(:,:)
          do i=1,maxnhwdata
              L(i,i)=d(i)
          enddo
      endif
      
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,maxnhwdata
* estimation location cross-covariance vector at this element
          ! Solve krig weighting
          do i=1,maxnhwdata
              b(i)=Rhhr(i,n)
          enddo 
          if(MethodFlag==2) then
              ! Using LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(maxnhwdata,L,backcovar,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(backcovar,maxnhwdata,c,b)
              call LUdecomp3(maxnhwdata,L,b,wts)
          endif
          
          est=0.
          ! Update h
          do i=1,maxnhwdata
              dif=hdatait(i)-hdata(i,2)
              est=est+wts(i)*dif
          enddo  
          esth(n)=esth(n)+est
          hdata(n,2)=hdata(n,2)+est
          weights(:,n)=wts(:)
      enddo ! End of n=1,maxnhwdata
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,esth,maxnhwdata)
      call SendInfo_r8_estf(nprocs,hdata(:,2),maxnhwdata)
      call SendInfo_r8_pms(nprocs,weights,maxnhwdata,maxnhwdata,
     & maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !write(112,'(<maxnhwdata>(2XF16.9))') (hdata(i,2),i=1,maxnhwdata)
      
*------- Calculate residual Rssr covariance matrix
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      do j=istart,iend
      !do j=1,maxnhwdata
          do i=1,maxnhwdata
          !do i=j,j
              backcovar(i,j)=0
              do n=1,maxnhwdata
                  backcovar(i,j)=backcovar(i,j)+Rhhr(n,i)*weights(n,j)
                  !backcovar(i,j)=backcovar(i,j)+Rhh(n,i)*weights(n,j) ! This one?
              enddo
          enddo 
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,backcovar,maxnhwdata,
     & maxnhwdata,maxnhwdata)
      !call SendInfo_r8_estf(nprocs,Rhhr_dia,maxnhwdata)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      Rhhr(:,:)=Rhhr(:,:)-backcovar(:,:)
      do j=1,maxnhwdata
          if(Rhhr(j,j).lt.0.0) Rhhr(j,j)=0.0
          Rhhr_dia(j)=Rhhr(j,j)  
      enddo
      
      !write(113,'(<maxnhwdata>(2XF16.9))') (Rhhr_dia(i),i=1,maxnhwdata)
      
      
      return
      endsubroutine fourDVar3
!*****************************************************************************************
!*****************************************************************************************
      