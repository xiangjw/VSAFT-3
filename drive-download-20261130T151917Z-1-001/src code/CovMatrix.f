
      subroutine CovariancePrimary(X,Y,
     * MXPRNT,NNODE,printmessage,
     & nmat,MatCenter,maxnhwdata,
     & isize,fftFlag,ncompfft,
     & fflag,cx,cy,var,model,Rffr,Rffr_fft,Rffr_dia,
     & sflag,cxs,cys,vars,models,Rssr,Rssr_fft,Rssr_dia,
     & aflag,cxa,cya,vara,modela,Raar,Raar_fft,Raar_dia,
     & nflag,cxn,cyn,varn,modeln,Rnnr,Rnnr_fft,Rnnr_dia,
     & tsflag,cxts,cyts,varts,modelts,Rtstsr_fft,Rtstsr,Rtstsr_dia,
     & trflag,cxtr,cytr,vartr,modeltr,Rtrtrr_fft,Rtrtrr,Rtrtrr_dia,
     & pflag,cxp,cyp,varp,modelp,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,Rppr_dia,
     & bchflag,cxBCH,cyBCH,varBCH,modelBCH,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,Roor_dia,
     & nprocs,myrank)
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      integer nprocs,myrank
      
	integer maxnd,maxnhwdata,nnode,nus
      integer i,j,k,kk,m,n
	integer MXPRNT
	real*8 X(NNODE),Y(NNODE)
	real*8 xcen,ycen,xdl,ydl,covmod
      
      integer model,MODELS,MODELA,MODELN,modelts,modeltr
	REAL*8 cx,cy,var,CXS,CYS,VARS,CXA,CYA,vara,CXN,CYN,varn
      REAL*8 cxts,cyts,varts,cxtr,cytr,vartr

      parameter(maxnd=20000)
      
      integer nmat,MatGridNum                   !nmat is the new variables for defining zonation 
      real*8 MatCenter(nmat,3)
      
      real*8 time_start,time_end
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 covmod_tmp
      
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
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size),Rppr_dia(nnode_pump*ntpump)
      real*8 cxp,cyp,varp
      integer ntpump
      real*8 ctp,zdl,zcen,covmod3d,pumpt(maxnd),pumptCenter(maxnd)
      integer mm,mmm
      ! Estimate pumping yuli 2016.05.17 end
      
      CHARACTER*128 string
      
      ! Estimate boundary head yuli 2017.10.16
      ! Prior.con
      integer bchflag
      real*8 cxBCH,cyBCH,ctBCH,varBCH
      integer modelBCH
      
      ! Estimated pumping time increment
      integer ntBCH
      real*8 BCHt(maxnd),BCHtCenter(maxnd)
      
      integer nnode_BCH
      integer node_to_be_est_BCH(nnode_BCH)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size),Roor_dia(nnode_BCH*ntBCH)
      ! Estimate boundary head yuli 2017.10.16

!------------------------------------------------------------
      ! Calculate Rff
      if(fftFlag/=1) then
          ! Lower left triangle
      if(fflag==1) call CrossRff(nnode,x,y,cx,cy,var,model,
     c               nmat,MatCenter,Rffr,isize,Rffr_dia,nprocs,myrank)
      if(sflag==1) call CrossRff(nnode,x,y,cxs,cys,vars,models,
     c               nmat,MatCenter,Rssr,isize,Rssr_dia,nprocs,myrank)
      if(aflag==1) call CrossRff(nnode,x,y,cxa,cya,vara,modela,
     c               nmat,MatCenter,Raar,isize,Raar_dia,nprocs,myrank)      
      if(nflag==1) call CrossRff(nnode,x,y,cxn,cyn,varn,modeln,
     c               nmat,MatCenter,Rnnr,isize,Rnnr_dia,nprocs,myrank)
      if(tsflag==1) call CrossRff(nnode,x,y,cxts,cyts,varts,modelts,
     c            nmat,MatCenter,Rtstsr,isize,Rtstsr_dia,nprocs,myrank)
      if(trflag==1) call CrossRff(nnode,x,y,cxtr,cytr,vartr,modeltr,
     c            nmat,MatCenter,Rtrtrr,isize,Rtrtrr_dia,nprocs,myrank)
!------------------------------------------------------------
      else
          ! fft compression
      if(fflag==1) call CrossRff_fft(nnode,x,y,cx,cy,var,model,
     c nmat,MatCenter,ncompfft,Rffr_fft,Rffr_dia,nprocs,myrank)
      if(sflag==1) call CrossRff_fft(nnode,x,y,cxs,cys,vars,models,
     c nmat,MatCenter,ncompfft,Rssr_fft,Rssr_dia,nprocs,myrank)
      if(aflag==1) call CrossRff_fft(nnode,x,y,cxa,cya,vara,modela,
     c nmat,MatCenter,ncompfft,Raar_fft,Raar_dia,nprocs,myrank)      
      if(nflag==1) call CrossRff_fft(nnode,x,y,cxn,cyn,varn,modeln,
     c nmat,MatCenter,ncompfft,Rnnr_fft,Rnnr_dia,nprocs,myrank)
      if(tsflag==1) call CrossRff_fft(nnode,x,y,cxts,cyts,varts,modelts,
     c nmat,MatCenter,ncompfft,Rtstsr_fft,Rtstsr_dia,nprocs,myrank)
      if(trflag==1) call CrossRff_fft(nnode,x,y,cxtr,cytr,vartr,modeltr,
     c nmat,MatCenter,ncompfft,Rtrtrr_fft,Rtrtrr_dia,nprocs,myrank)
      endif
!------------------------------------------------------------
      ! Calculate Rppr
      ! Estimate pumping yuli 2016.05.17
      if(pflag==1) call CrossRff2(nnode,x,y,maxnhwdata,
     & cxp,cyp,varp,modelp,
     & ntpump,pumpt,ctp,pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,Rppr_dia,nprocs,myrank)
      ! Calculate Roor
      ! Estimate boundary head yuli 2017.10.16
      if(bchflag==1) call CrossRff2(nnode,x,y,maxnhwdata,
     & cxBCH,cyBCH,varBCH,modelBCH,
     & ntBCH,BCHt,ctBCH,BCHtCenter,nnode_BCH,
     & node_to_be_est_BCH,
     & Roor_node,Roor_size,Roor_dia,nprocs,myrank)
      
      return
      endsubroutine CovariancePrimary
      
      subroutine CovariancePrimary3D(X,Y,z,
     * MXPRNT,NNODE,printmessage,
     & nmat,MatCenter,maxnhwdata,
     & isize,fftFlag,ncompfft,
     & fflag,cx,cy,cz,var,model,Rffr,Rffr_fft,Rffr_dia,
     & sflag,cxs,cys,czs,vars,models,Rssr,Rssr_fft,Rssr_dia,
     & aflag,cxa,cya,vara,modela,Raar,Raar_fft,Raar_dia,
     & nflag,cxn,cyn,varn,modeln,Rnnr,Rnnr_fft,Rnnr_dia,
     & tsflag,cxts,cyts,varts,modelts,Rtstsr_fft,Rtstsr,Rtstsr_dia,
     & trflag,cxtr,cytr,vartr,modeltr,Rtrtrr_fft,Rtrtrr,Rtrtrr_dia,
     & pflag,cxp,cyp,varp,modelp,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,Rppr_dia,
     & bchflag,cxBCH,cyBCH,varBCH,modelBCH,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,Roor_dia,
     & nprocs,myrank)
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      integer nprocs,myrank
      
	integer maxnd,maxnhwdata,nnode,nus
      integer i,j,k,kk,m,n
	integer MXPRNT
	real*8 X(NNODE),Y(NNODE),Z(NNODE)
	real*8 xcen,ycen,xdl,ydl,covmod
      
      integer model,MODELS,MODELA,MODELN,modelts,modeltr
	REAL*8 cx,cy,cz,var,CXS,CYS,czs,VARS,CXA,CYA,vara,CXN,CYN,varn
      REAL*8 cxts,cyts,varts,cxtr,cytr,vartr

      parameter(maxnd=20000)
      
      integer nmat,MatGridNum                   !nmat is the new variables for defining zonation 
      real*8 MatCenter(Nmat,4)
      
      real*8 time_start,time_end
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 covmod_tmp
      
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
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size),Rppr_dia(nnode_pump*ntpump)
      real*8 cxp,cyp,varp
      integer ntpump
      real*8 ctp,zdl,zcen,covmod3d,pumpt(maxnd),pumptCenter(maxnd)
      integer mm,mmm
      ! Estimate pumping yuli 2016.05.17 end
      
      CHARACTER*128 string
      
      ! Estimate boundary head yuli 2017.10.16
      ! Prior.con
      integer bchflag
      real*8 cxBCH,cyBCH,ctBCH,varBCH
      integer modelBCH
      
      ! Estimated pumping time increment
      integer ntBCH
      real*8 BCHt(maxnd),BCHtCenter(maxnd)
      
      integer nnode_BCH
      integer node_to_be_est_BCH(nnode_BCH)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size),Roor_dia(nnode_BCH*ntBCH)
      ! Estimate boundary head yuli 2017.10.16

!------------------------------------------------------------
      ! Calculate Rff
          ! Lower left triangle
      if(fflag==1) call CrossRff_3D2(nnode,x,y,z,cx,cy,cz,var,
     c model,nmat,MatCenter,Rffr,isize,Rffr_dia,nprocs,myrank)
      if(sflag==1) call CrossRff_3D2(nnode,x,y,z,cxs,cys,czs,vars,
     c models,nmat,MatCenter,Rssr,isize,Rssr_dia,nprocs,myrank)

!------------------------------------------------------------
      ! Calculate Rppr
      ! Estimate pumping yuli 2016.05.17
      if(pflag==1) call CrossRff2(nnode,x,y,maxnhwdata,
     & cxp,cyp,varp,modelp,
     & ntpump,pumpt,ctp,pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,Rppr_dia,nprocs,myrank)
      ! Calculate Roor
      ! Estimate boundary head yuli 2017.10.16
      if(bchflag==1) call CrossRff2(nnode,x,y,maxnhwdata,
     & cxBCH,cyBCH,varBCH,modelBCH,
     & ntBCH,BCHt,ctBCH,BCHtCenter,nnode_BCH,
     & node_to_be_est_BCH,
     & Roor_node,Roor_size,Roor_dia,nprocs,myrank)
      
      return
      endsubroutine
!************************************************************
!************************************************************
!******! calculate cross-covariance between storage and storage
	Subroutine CrossRff_fft(nnode,x,y,cx,cy,var,model,
     & nmat,MatCenter,ncompfft,Rffr_fft,Rffr_dia,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer nnode,model,nmat
	real*8 cx,cy,cz,var,covmod,MatCenter(Nmat,4)
      !integer*8 isize
	real*8 x(nnode),y(nnode)
      
	integer j,n
	real*8 xdl,ydl,zdl,xcen,ycen,zcen,covmod_tmp
      
      real*8 tstart,tend
      
      ! Rffr fft compression
      integer ncompfft
      real*8 Rffr_tmp(nmat),Rffr_fft(ncompfft,3,nmat),
     & Rffr_spec(ncompfft,3)
      real*8 Rffr_dia(nmat)
      
      
      ! Rff
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rff.'
      !endif
      do j=istart,iend
      !do j=1,nmat
          xdl=MatCenter(j,2)
          ydl=MatCenter(j,3)
          do n=1,nmat
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &        cx,cy,var,model)
              Rffr_tmp(n)=covmod_tmp
          enddo
          
          ! Compression
          call fft(Rffr_tmp,nmat,1,Rffr_spec,ncompfft)
          Rffr_fft(:,:,j)=Rffr_spec(:,:)
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_Rffr_fft(nprocs,Rffr_fft,nmat,ncompfft)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Diagonal term
      do j=1,nmat
          Rffr_dia(j)=var
      enddo
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rff Done.',(tend-tstart),'secs'
      !endif
      
	return
      endsubroutine CrossRff_fft
!********************************************************************************!
!********************************************************************************!
      subroutine CrossRff2(nnode,x,y,maxnhwdata,
     & cxp,cyp,varp,modelp,
     & ntpump,pumpt,ctp,pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,Rppr_dia,nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd,maxnhwdata,nnode
      parameter(maxnd=20000)
	real*8 X(NNODE),Y(NNODE)
      
      integer i,j,k,kk,n
	real*8 xdl,ydl,xcen,ycen
      real*8 covmod,covmod_tmp
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size),Rppr_dia(nnode_pump*ntpump)
      real*8 cxp,cyp,varp
      integer ntpump
      real*8 ctp,zdl,zcen,covmod3d,pumpt(maxnd),pumptCenter(maxnd)
      integer mm,mmm
      ! Estimate pumping yuli 2016.05.17 end
      
      
      if(ntpump==1) then
          !do i=1,maxnhwdata
              do j=1,nnode_pump
                  xdl=x(node_to_be_est_pump(j))
                  ydl=y(node_to_be_est_pump(j))
                  !sumRph=0.
                  !do n=1,nnode_pump
                  do n=1,j
                      xcen=x(node_to_be_est_pump(n))
					ycen=y(node_to_be_est_pump(n))
                      covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &                cxp,cyp,varp,modelp)
                      !if(n<=j) Rppr_node(j*(j-1)/2+n)=covmod_tmp
                      Rppr_node(j*(j-1)/2+n)=covmod_tmp
                    !sumRph=sumRph+Jph_node(n,i)*covmod_tmp
                  enddo
                  !Rph_node(j,i)=sumRph
               enddo   
          !enddo 
      else
      !open(777,file="Rpp.dat")
          !do i=1,maxnhwdata
              do k=1,ntpump
                  do j=1,nnode_pump
                      xdl=x(node_to_be_est_pump(j))
                      ydl=y(node_to_be_est_pump(j))
                      zdl=pumptCenter(k)
                      !sumRph=0.
                      
                      mmm=(k-1)*nnode_pump+j
                      !do kk=1,ntpump
                      do kk=1,k
                          !do n=1,nnode_pump
                          do n=1,j
                              xcen=x(node_to_be_est_pump(n))
                              ycen=y(node_to_be_est_pump(n))
                              zcen=pumptCenter(kk)
                              covmod_tmp=covmod3d(xcen,xdl,ycen,ydl,
     & cxp,cyp,varp,modelp,zcen,zdl,ctp)
      !write(777,'(2XF10.5)',advance='no') covmod_tmp                 
                              mm=(kk-1)*nnode_pump+n
    !                          if(mm <= mmm) 
    ! & Rppr_node(mmm*(mmm-1)/2+mm)=covmod_tmp
                              Rppr_node(mmm*(mmm-1)/2+mm)=covmod_tmp
                              !sumRph=sumRph+Jph_node(mm,i)*covmod_tmp
                          enddo
                      enddo
      !write(777,*)
                  !Rph_node(mmm,i)=sumRph
                  enddo
              enddo   
          !enddo
      endif
      !     close(777)
      
      ! Diagonal term
      do j=1,nnode_pump*ntpump
          Rppr_dia(j)=varp
      enddo
      
      
      return
      endsubroutine CrossRff2
!********************************************************************************!
!********************************************************************************!
      subroutine CovMatrix(maxnhwdata,nmat,Rhh,
     & isize,fftFlag,ncompfft,
     & fflag,Jfh,Rfh,Rffr,Rffr_fft,
     & sflag,Jsh,Rsh,Rssr,Rssr_fft,
     & aflag,Jah,Rah,Raar,Raar_fft,
     & nflag,Jnh,Rnh,Rnnr,Rnnr_fft,
     & tsflag,Jtsh,Rtsh,Rtstsr,Rtstsr_fft,
     & trflag,Jtrh,Rtrh,Rtrtrr,Rtrtrr_fft,
     & pflag,Jph_node,Rph_node,Rppr_node,Rppr_size,nnode_pump,ntpump,
     & bchflag,Joh_node,Roh_node,Roor_node,Roor_size,nnode_BCH,
     & ntBCH,
     & nprocs,myrank)
                                            !arguments related to zone are added by Rubin 20151113)
	IMPLICIT NONE
      
	integer maxnhwdata,nmat

	integer nprocs,myrank,i,j,k
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     & Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     & Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
	real*8 Jfh(nmat,maxnhwdata),Jsh(nmat,maxnhwdata),
     & Jah(nmat,maxnhwdata),Jnh(nmat,maxnhwdata),
     & Jtsh(nmat,maxnhwdata),Jtrh(nmat,maxnhwdata)
      
      integer*8 isize
	real*8 Rffr(isize),Rssr(isize),Raar(isize),
     & Rnnr(isize),Rtstsr(isize),Rtrtrr(isize)
      
      ! Rffr fft compression
      integer fftFlag,ncompfft
      real*8 Rffr_fft(ncompfft,3,nmat),Rssr_fft(ncompfft,3,nmat),
     & Raar_fft(ncompfft,3,nmat),Rnnr_fft(ncompfft,3,nmat),
     & Rtstsr_fft(ncompfft,3,nmat),Rtrtrr_fft(ncompfft,3,nmat)
      
	real*8 Rhh(maxnhwdata,maxnhwdata)
      
      integer pflag,nnode_pump
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      real*8 Jph_node(nnode_pump*ntpump,maxnhwdata)
      integer ntpump
      
      integer bchflag,nnode_BCH
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size)
      real*8 Joh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer ntBCH

	
!****Calculate Rfh           
             ! zonational method              !Add by Rubin, 20151117
             ! rubin start
      if(fftFlag/=1) then
           if(fflag==1) 
     &call CrossRfh2(nmat,Jfh,maxnhwdata,Rfh,Rffr,isize,nprocs,myrank)
           if(sflag==1) 
     &call CrossRfh2(nmat,Jsh,maxnhwdata,Rsh,Rssr,isize,nprocs,myrank)
           if(aflag==1) 
     &call CrossRfh2(nmat,Jah,maxnhwdata,Rah,Raar,isize,nprocs,myrank)
           if(nflag==1) 
     &call CrossRfh2(nmat,Jnh,maxnhwdata,Rnh,Rnnr,isize,nprocs,myrank)
           if(tsflag==1) 
     &call CrossRfh2(nmat,Jtsh,maxnhwdata,Rtsh,Rtstsr,
     &                  isize,nprocs,myrank)
           if(trflag==1) 
     &call CrossRfh2(nmat,Jtrh,maxnhwdata,Rtrh,Rtrtrr,
     &                  isize,nprocs,myrank)
      else
           if(fflag==1) 
     &call CrossRfh_fft(nmat,Jfh,maxnhwdata,Rfh,Rffr_fft,ncompfft,
     &nprocs,myrank)
           if(sflag==1) 
     &call CrossRfh_fft(nmat,Jsh,maxnhwdata,Rsh,Rssr_fft,ncompfft,
     &nprocs,myrank)
           if(aflag==1) 
     &call CrossRfh_fft(nmat,Jah,maxnhwdata,Rah,Raar_fft,ncompfft,
     &nprocs,myrank)
           if(nflag==1) 
     &call CrossRfh_fft(nmat,Jnh,maxnhwdata,Rnh,Rnnr_fft,ncompfft,
     &nprocs,myrank)
           if(tsflag==1) 
     &call CrossRfh_fft(nmat,Jtsh,maxnhwdata,Rtsh,Rtstsr_fft,ncompfft,
     &nprocs,myrank)
           if(trflag==1) 
     &call CrossRfh_fft(nmat,Jtrh,maxnhwdata,Rtrh,Rtrtrr_fft,ncompfft,
     &nprocs,myrank)
      endif
           if(pflag==1)
     &call CrossRfh(nnode_pump*ntpump,Jph_node,maxnhwdata,Rph_node,
     &                  Rppr_node,Rppr_size,nprocs,myrank)
           if(bchflag==1)
     &call CrossRfh(nnode_BCH*ntBCH,Joh_node,maxnhwdata,Roh_node,
     &                  Roor_node,Roor_size,nprocs,myrank)
      
   !   open(777,file='Rfh.dat')
   !   do i=1,nmat
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  &     (Jfh(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
   !   open(777,file='Rph.dat')
   !   do i=1,nnode_pump*ntpump
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  &     (Rph_node(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
      
      
            ! Rubin end

!****calculate residual Rhh covariance
       ! Rubin start
       ! Rhh for material block, Rubin
       call CovarRhh(nmat,maxnhwdata,Rhh,
     & fflag,Rfh,Jfh,
     & sflag,Rsh,Jsh,
     & aflag,Rah,Jah,
     & nflag,Rnh,Jnh,
     & tsflag,Rtsh,Jtsh,
     & trflag,Rtrh,Jtrh,
     & pflag,Rph_node,Jph_node,nnode_pump,ntpump,
     & bchflag,Roh_node,Joh_node,nnode_BCH,ntBCH,
     & nprocs,myrank)
       ! Rubin end
   !   open(777,file='Rhh.dat')
   !   do i=1,maxnhwdata
   !       write(777,'(<maxnhwdata>(2XF20.12))') 
   !  &     (Rhh(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
   !   open(777,file='rhoph.dat')
   !   do j=1, maxnhwdata
   !       do i=1,nnode_pump*ntpump
   !           Rph_node(i,j) = 
   !  &Rph_node(i,j)/Rppr_node(i*(i+1)/2)**0.5/Rhh(j,j)**0.5
   !       enddo
   !   enddo
   !   do i=1,nnode_pump*ntpump
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  & (Rph_node(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
      
      return
	endsubroutine CovMatrix
!********************************************************************************!
!********************************************************************************!
      subroutine CovMatrix2(maxnhwdata,nmat,Rhh,
     & isize,ModDims23,MatCenter,cx,cy,cz,var,model,
     & fflag,Jfh,Rfh,Rffr,
     & sflag,Jsh,Rsh,Rssr,
     & aflag,Jah,Rah,Raar,
     & nflag,Jnh,Rnh,Rnnr,
     & tsflag,Jtsh,Rtsh,Rtstsr,
     & trflag,Jtrh,Rtrh,Rtrtrr,
     & pflag,Jph_node,Rph_node,Rppr_node,Rppr_size,nnode_pump,ntpump,
     & bchflag,Joh_node,Roh_node,Roor_node,Roor_size,nnode_BCH,
     & ntBCH,
     & nprocs,myrank)
                                            !arguments related to zone are added by Rubin 20151113)
	IMPLICIT NONE
      
	integer maxnhwdata,nmat,ModDims23

	integer nprocs,myrank,i,j,k
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     & Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     & Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
	real*8 Jfh(nmat,maxnhwdata),Jsh(nmat,maxnhwdata),
     & Jah(nmat,maxnhwdata),Jnh(nmat,maxnhwdata),
     & Jtsh(nmat,maxnhwdata),Jtrh(nmat,maxnhwdata)
      
      integer*8 isize
	real*8 Rffr(isize),Rssr(isize),Raar(isize),
     & Rnnr(isize),Rtstsr(isize),Rtrtrr(isize)
      
	real*8 Rhh(maxnhwdata,maxnhwdata)
      
      integer pflag,nnode_pump
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      real*8 Jph_node(nnode_pump*ntpump,maxnhwdata)
      integer ntpump
      
      integer bchflag,nnode_BCH
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size)
      real*8 Joh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer ntBCH
      
      integer model
      real*8 cx,cy,cz,var
      real*8 MatCenter(nmat,4)

	
!****Calculate Rfh           
             ! zonational method              !Add by Rubin, 20151117
             ! rubin start
      if(ModDims23==2) then
           if(fflag==1) 
     &call CrossRfh6(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(sflag==1) 
     &call CrossRfh6(nmat,Jsh,maxnhwdata,Rsh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(aflag==1) 
     &call CrossRfh6(nmat,Jah,maxnhwdata,Rah,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(nflag==1) 
     &call CrossRfh6(nmat,Jnh,maxnhwdata,Rnh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(tsflag==1) 
     &call CrossRfh6(nmat,Jtsh,maxnhwdata,Rtsh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(trflag==1) 
     &call CrossRfh6(nmat,Jtrh,maxnhwdata,Rtrh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           
      elseif(ModDims23==3) then
           if(fflag==1) 
     &call CrossRfh5(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(sflag==1) 
     &call CrossRfh5(nmat,Jsh,maxnhwdata,Rsh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(aflag==1) 
     &call CrossRfh5(nmat,Jah,maxnhwdata,Rah,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(nflag==1) 
     &call CrossRfh5(nmat,Jnh,maxnhwdata,Rnh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(tsflag==1) 
     &call CrossRfh5(nmat,Jtsh,maxnhwdata,Rtsh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
           if(trflag==1) 
     &call CrossRfh5(nmat,Jtrh,maxnhwdata,Rtrh,MatCenter,
     & cx,cy,cz,var,model,nprocs,myrank)
      endif
    !       if(pflag==1)
    ! &call CrossRfh(nnode_pump*ntpump,Jph_node,maxnhwdata,Rph_node,
    ! &                  Rppr_node,Rppr_size,nprocs,myrank)
    !       if(bchflag==1)
    ! &call CrossRfh(nnode_BCH*ntBCH,Joh_node,maxnhwdata,Roh_node,
    ! &                  Roor_node,Roor_size,nprocs,myrank)
      
   !   open(777,file='Rfh.dat')
   !   do i=1,nmat
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  &     (Jfh(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
   !   open(777,file='Rph.dat')
   !   do i=1,nnode_pump*ntpump
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  &     (Rph_node(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
      
      
            ! Rubin end

!****calculate residual Rhh covariance
       ! Rubin start
       ! Rhh for material block, Rubin
       call CovarRhh(nmat,maxnhwdata,Rhh,
     & fflag,Rfh,Jfh,
     & sflag,Rsh,Jsh,
     & aflag,Rah,Jah,
     & nflag,Rnh,Jnh,
     & tsflag,Rtsh,Jtsh,
     & trflag,Rtrh,Jtrh,
     & pflag,Rph_node,Jph_node,nnode_pump,ntpump,
     & bchflag,Roh_node,Joh_node,nnode_BCH,ntBCH,
     & nprocs,myrank)
       ! Rubin end
   !   open(777,file='Rhh.dat')
   !   do i=1,maxnhwdata
   !       write(777,'(<maxnhwdata>(2XF20.12))') 
   !  &     (Rhh(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
   !   open(777,file='rhoph.dat')
   !   do j=1, maxnhwdata
   !       do i=1,nnode_pump*ntpump
   !           Rph_node(i,j) = 
   !  &Rph_node(i,j)/Rppr_node(i*(i+1)/2)**0.5/Rhh(j,j)**0.5
   !       enddo
   !   enddo
   !   do i=1,nnode_pump*ntpump
   !       write(777,'(<maxnhwdata>(2XF10.6))') 
   !  & (Rph_node(i,k),k=1,maxnhwdata)
   !   enddo
   !   close(777)
      
      return
      endsubroutine
**************************************************************************
**************************************************************************
      Subroutine CrossRfh(nmat,Jfh,maxnhwdata,Rfh,Rffr,
     c isize,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer i,j,n
	real*8 sumRfh
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      integer*8 isize
	real*8 Rffr(isize)
      
      real*8 tstart,tend
      
      
      ! Rfh
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rfh.'
      !endif
      !do j=1,nmat
      !    do n=1,nmat
      !        Rffr(j*(j-1)/2+n)=0
      !    enddo
      !    Rffr(j*(j-1)/2+j)=1
      !enddo
      
      
      do i=istart,iend
      !do i=1,maxnhwdata
          do j=1,nmat
              sumRfh=0.
              do n=1,nmat
                if (n.le.j) then
				sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
			  else
				sumRfh=sumRfh+Jfh(n,i)*Rffr(n*(n-1)/2+j) !Jfh*Rffr, Rffr: right diagnoal term
                endif
              enddo
              !do n=1,j
              !    sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
              !enddo
              !do n=j+1,nmat
			!	sumRfh=sumRfh+Jfh(n,i)*Rffr(n*(n-1)/2+j) !Jfh*Rffr, Rffr: right diagnoal term
              !enddo
              Rfh(j,i)=sumRfh
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh,nmat,maxnhwdata,maxnhwdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rfh Done.',(tend-tstart)/60,'min'
      !endif
      
	return
      endsubroutine CrossRfh
**************************************************************************
**************************************************************************
      Subroutine CrossRfh_fft(nmat,Jfh,maxnhwdata,Rfh,Rffr_fft,
     c ncompfft,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer i,j,n
	real*8 sumRfh
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      !integer*8 isize
	!real*8 Rffr(isize)
      
      real*8 tstart,tend
      
      ! Rffr fft compression
      integer ncompfft
      real*8 Rffr_tmp(nmat),Rffr_fft(ncompfft,3,nmat),
     & Rffr_spec(ncompfft,3)
      real*8 Rfh_t(maxnhwdata,nmat)
      
      
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rfh.'
      !endif
      
      !! Rfh
      !call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !do i=istart,iend
      !!do i=1,maxnhwdata
      !    do j=1,nmat
      !        ! Decompression
      !        Rffr_spec(:,:)=Rffr_fft(:,:,j)
      !        call fft(Rffr_tmp,nmat,-1,Rffr_spec,ncompfft)
      !    
      !        sumRfh=0.
      !        do n=1,nmat
      !            sumRfh=sumRfh+Jfh(n,i)*Rffr_tmp(n) !Jfh*Rffr
      !        enddo
      !        Rfh(j,i)=sumRfh
      !     enddo   
      !enddo
      ! Rfh transpose
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do j=istart,iend
      !do j=1,nmat
          ! Decompression
          Rffr_spec(:,:)=Rffr_fft(:,:,j)
          call fft(Rffr_tmp,nmat,-1,Rffr_spec,ncompfft)
          
          do i=1,maxnhwdata
              sumRfh=0.
              do n=1,nmat
                  sumRfh=sumRfh+Jfh(n,i)*Rffr_tmp(n) !Jfh*Rffr
              enddo
              Rfh_t(i,j)=sumRfh
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !call SendInfo_r8_pms(nprocs,Rfh,nmat,maxnhwdata,maxnhwdata)
      call SendInfo_r8_pms(nprocs,Rfh_t,maxnhwdata,nmat,nmat)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Rfh
      do j=1,nmat
          do i=1,maxnhwdata
              Rfh(j,i)=Rfh_t(i,j)
          enddo
      enddo
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rfh Done.',(tend-tstart)/60,'min'
      !endif
      
	return
      endsubroutine CrossRfh_fft
**************************************************************************
**************************************************************************
! Rubin added
! calculate covariance of pressure head based on storage and hydraulic conductivity   !Rubin
	Subroutine CovarRhh(nmat,maxnhwdata,Rhh,
     & fflag,Rfh,Jfh,
     & sflag,Rsh,Jsh,
     & aflag,Rah,Jah,
     & nflag,Rnh,Jnh,
     & tsflag,Rtsh,Jtsh,
     & trflag,Rtrh,Jtrh,
     & pflag,Rph_node,Jph_node,nnode_pump,ntpump,
     & bchflag,Roh_node,Joh_node,nnode_BCH,ntBCH,
     & nprocs,myrank)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer i,j,n
	integer nmat,maxnhwdata
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	real*8 Jfh(nmat,maxnhwdata),Jsh(nmat,maxnhwdata),
     * Jah(nmat,maxnhwdata),Jnh(nmat,maxnhwdata),
     * Jtsh(nmat,maxnhwdata),Jtrh(nmat,maxnhwdata)
      real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     * Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     * Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      real*8 sumRfh
      
	real*8 Rhh(maxnhwdata,maxnhwdata)
	
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag,nnode_pump
	real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
	real*8 Jph_node(nnode_pump*ntpump,maxnhwdata)
      integer ntpump
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,nnode_BCH
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      real*8 Joh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer ntBCH
      
      
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      do j=istart,iend
      !do j=1,maxnhwdata
          Rhh(:,j)=0.0
      enddo
      
      if (fflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rfh(n,i)*Jfh(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      if (sflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rsh(n,i)*Jsh(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      
      ! Estimate pumping yuli 2016.05.17
      if (pflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nnode_pump*ntpump
                      sumRfh=sumRfh+Rph_node(n,i)*Jph_node(n,j)
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      
      if (aflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rah(n,i)*Jah(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      if (nflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rnh(n,i)*Jnh(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      if (tsflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rtsh(n,i)*Jtsh(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      if (trflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nmat
                      sumRfh=sumRfh+Rtrh(n,i)*Jtrh(n,j)             !Rfh*Jfh =Rhh
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo    
          enddo
      endif
      
      ! Estimate boundary head yuli 2017.10.16
      if (bchflag==1) then
          call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
          do j=istart,iend
          !do j=1,maxnhwdata
               do i=1,maxnhwdata !!! Can reduce the calculation by applying Rhh(i,j)=Rhh(j,i). !!! yu-li 2017.03.28
                  sumRfh=0.
                  do n=1,nnode_BCH*ntBCH
                      sumRfh=sumRfh+Roh_node(n,i)*Joh_node(n,j)
                  enddo
                  Rhh(i,j)=Rhh(i,j)+sumRfh
               enddo  
          enddo
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rhh,maxnhwdata,
     & maxnhwdata,maxnhwdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
            !open(777,file="Rhh.dat")
            !do i=1,maxnhwdata
            !  write(777,*) (Rhh(i,j),j=1,maxnhwdata)
            !enddo
            !close(777)
!	 write(30,'(20e12.3)') ((covar(i,j),j=1,nhwdata),i=1,nhwdata)   
	return
	end
      Subroutine CrossRfh2(nmat,Jfh,maxnhwdata,Rfh,Rffr,
     c isize,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer ii,i,j,k,m,n
	real*8 sumRfh
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      integer*8 isize,kk,kk2
	real*8 Rffr(isize)
      
      real*8 tstart,tend
      real*8 tmpJ
      
      
      ! Rfh
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      !if(myrank==0) then
      !    call cpu_time(tstart)
	!    write(*,*) 'Start construct Rfh.'
      !endif
      !do j=1,nmat
      !    do n=1,nmat
      !        Rffr(j*(j-1)/2+n)=0
      !    enddo
      !    Rffr(j*(j-1)/2+j)=1
      !enddo
      
      
      !do i=istart,iend
      !!do i=1,maxnhwdata
      !    do j=1,nmat
      !        sumRfh=0.
      !        do n=1,nmat
      !          if (n.le.j) then
      !            sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
	!		  else
      !            sumRfh=sumRfh+Jfh(n,i)*Rffr(n*(n-1)/2+j) !Jfh*Rffr, Rffr: right diagnoal term
      !          endif
      !        enddo
      !        Rfh(j,i)=sumRfh
      !     enddo   
      !enddo
      
      ! Reduce cache miss
      !do i=istart,iend
      !!do i=1,maxnhwdata
      !    Rfh(:,i)=0
      !    do j=1,nmat
      !        sumRfh=0.
      !        kk=j*(j-1)/2
      !        do n=1,j
      !            sumRfh=sumRfh+Jfh(n,i)*Rffr(kk+n) !Jfh*Rffr, Rffr: left diagnoal term
      !        enddo
      !        Rfh(j,i)=Rfh(j,i)+sumRfh
      !    enddo   
      !    do n=1,nmat
      !        kk=n*(n-1)/2
      !        do j=1,n-1
      !            sumRfh=Jfh(n,i)*Rffr(kk+j) !Jfh*Rffr, Rffr: right diagnoal term
      !            Rfh(j,i)=Rfh(j,i)+sumRfh
      !        enddo
      !     enddo   
      !enddo
      
      ! Avoid multipling error when the integer is too huge.
      !do i=istart,iend
      !!do i=1,maxnhwdata
      !    Rfh(:,i)=0
      !    do j=1,nmat
      !        sumRfh=0.
      !        
      !        ! Avoid multipling error when the integer is too huge.
      !        kk=0
      !        m=mod(j-1,3) ! remainder 
      !        k=(j-1-m)/3
      !        do ii=1,2
      !            kk=kk+j*k
      !        enddo
      !        kk=kk+j*(k+m)
      !        kk=kk/2
      !        do n=1,j
      !            ! Avoid multipling error when the integer is too huge.
      !            kk2=kk+n
	!			sumRfh=sumRfh+Jfh(n,i)*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
	!			!sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
      !        enddo
      !        Rfh(j,i)=Rfh(j,i)+sumRfh
      !    enddo   
      !    do n=1,nmat
      !        ! Avoid multipling error when the integer is too huge.
      !        kk=0
      !        m=mod(n-1,3) ! remainder 
      !        k=(n-1-m)/3
      !        do ii=1,2
      !            kk=kk+n*k
      !        enddo
      !        kk=kk+n*(k+m)
      !        kk=kk/2
      !        do j=1,n-1
      !            
      !            ! Avoid multipling error when the integer is too huge.
      !            kk2=kk+j
	!			sumRfh=Jfh(n,i)*Rffr(kk2) !Jfh*Rffr, Rffr: right diagnoal term
	!			!sumRfh=Jfh(n,i)*Rffr(n*(n-1)/2+j) !Jfh*Rffr, Rffr: right diagnoal term
      !            Rfh(j,i)=Rfh(j,i)+sumRfh
      !        enddo
      !     enddo   
      !enddo
      
      ! Avoid multipling error when the integer is too huge.
      do i=istart,iend
      !do i=1,maxnhwdata
          Rfh(:,i)=0
          do j=1,nmat
              sumRfh=0.
              
              ! Avoid multipling error when the integer is too huge.
              kk=0
              m=mod(j-1,3) ! remainder 
              k=(j-1-m)/3
              do ii=1,2
                  kk=kk+j*k
              enddo
              kk=kk+j*(k+m)
              kk=kk/2
              
              tmpJ=Jfh(j,i)
              do n=1,j-1
                  ! Avoid multipling error when the integer is too huge.
                  kk2=kk+n
				sumRfh=sumRfh+Jfh(n,i)*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
				!sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
                  
				Rfh(n,i)=Rfh(n,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: right diagnoal term
				!Rfh(n,i)=Rfh(n,i)+Jfh(j,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: right diagnoal term
              enddo
              Rfh(j,i)=Rfh(j,i)+sumRfh
              
              ! Avoid multipling error when the integer is too huge.
              kk2=kk+j
              Rfh(j,i)=Rfh(j,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
              !Rfh(j,i)=Rfh(j,i)+Jfh(j,i)*Rffr(j*(j-1)/2+j) !Jfh*Rffr, Rffr: left diagnoal term
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh,nmat,maxnhwdata,maxnhwdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rfh Done.',(tend-tstart)/60,'min'
      !endif
      
	return
      endsubroutine
      Subroutine CrossRfh3(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     c cx,cy,cz,var,model,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer ii,i,j,k,m,n
	real*8 sumRfh
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      !integer*8 isize,kk,kk2
	!real*8 Rffr(isize)
      
      real*8 tstart,tend
      real*8 tmpJ
      
      integer model
      real*8 covmod_3D,covmod_tmp,cx,cy,cz,var
      real*8 MatCenter(Nmat,4),xdl,ydl,zdl,xcen,ycen,zcen
      
      
      ! Rfh
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      ! Avoid multipling error when the integer is too huge.
      do i=istart,iend
      !do i=1,maxnhwdata
          Rfh(:,i)=0
          do j=1,nmat
              sumRfh=0.
              
              xdl=MatCenter(j,2)
              ydl=MatCenter(j,3)
              zdl=MatCenter(j,4)
              
              ! Avoid multipling error when the integer is too huge.
              !kk=0
              !m=mod(j-1,3) ! remainder 
              !k=(j-1-m)/3
              !do ii=1,2
              !    kk=kk+j*k
              !enddo
              !kk=kk+j*(k+m)
              !kk=kk/2
              
              tmpJ=Jfh(j,i)
              do n=1,j-1
                  xcen=MatCenter(n,2)
                  ycen=MatCenter(n,3)
                  zcen=MatCenter(n,4)
    !             covmod_tmp=covmod(xcen,xdl,ycen,ydl,
    ! &        cx,cy,var,model)
                  covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
     &        cx,cy,cz,var,model)
                  
                  ! Avoid multipling error when the integer is too huge.
                  sumRfh=sumRfh+Jfh(n,i)*covmod_tmp !Jfh*Rffr, Rffr: left diagnoal term
				!kk2=kk+n
                  !sumRfh=sumRfh+Jfh(n,i)*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
				!sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
                  
				Rfh(n,i)=Rfh(n,i)+tmpJ*covmod_tmp !Jfh*Rffr, Rffr: right diagnoal term
				!Rfh(n,i)=Rfh(n,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: right diagnoal term
				!Rfh(n,i)=Rfh(n,i)+Jfh(j,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: right diagnoal term
              enddo
              Rfh(j,i)=Rfh(j,i)+sumRfh
              
              
              xcen=MatCenter(j,2)
              ycen=MatCenter(j,3)
              zcen=MatCenter(j,4)
    !          covmod_tmp=covmod(xcen,xdl,ycen,ydl,
    ! &        cx,cy,var,model)
              covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
     &        cx,cy,cz,var,model)
              
              ! Avoid multipling error when the integer is too huge.
              Rfh(j,i)=Rfh(j,i)+tmpJ*covmod_tmp !Jfh*Rffr, Rffr: left diagnoal term
              !kk2=kk+j
              !Rfh(j,i)=Rfh(j,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
              !Rfh(j,i)=Rfh(j,i)+Jfh(j,i)*Rffr(j*(j-1)/2+j) !Jfh*Rffr, Rffr: left diagnoal term
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh,nmat,maxnhwdata,maxnhwdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rfh Done.',(tend-tstart)/60,'min'
      !endif
      
	return
      endsubroutine
      Subroutine CrossRfh5(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     c cx,cy,cz,var,model,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer i,j,k,m,n
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      real*8 tstart,tend
      
      integer model
      real*8 covmod_3D,covmod_tmp,cx,cy,cz,var
      real*8 MatCenter(Nmat,4),xdl,ydl,zdl,xcen,ycen,zcen
      
      real*8 Rfh2(maxnhwdata,nmat),Rff(nmat)
      
      
      ! Rfh
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nmat
          xdl=MatCenter(i,2)
          ydl=MatCenter(i,3)
          zdl=MatCenter(i,4)
          
          do n=1,nmat
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              zcen=MatCenter(n,4)
    !         covmod_tmp=covmod(xcen,xdl,ycen,ydl,
    ! &        cx,cy,var,model)
              covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
     &        cx,cy,cz,var,model)
              !if(covmod_tmp<0.0001) covmod_tmp=0.0
              Rff(n)=covmod_tmp
          enddo
          
          Rfh2(:,i)=0
          do j=1,maxnhwdata
              do n=1,nmat
                  !Rfh2(j,i)=Rfh2(j,i)+Jfh(n,j)*Rff(n)
                  if(Rff(n)>=0.0001) Rfh2(j,i)=Rfh2(j,i)+Jfh(n,j)*Rff(n)
              enddo
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh2,maxnhwdata,nmat,nmat)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      Rfh(:,:)=transpose(Rfh2(:,:))
      
	return
      endsubroutine
      Subroutine CrossRfh4(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     c cx,cy,cz,var,model,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer ii,i,j,k,m,n
	real*8 sumRfh
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      !integer*8 isize,kk,kk2
	!real*8 Rffr(isize)
      
      real*8 tstart,tend
      real*8 tmpJ
      
      integer model
      real*8 covmod,covmod_tmp,cx,cy,cz,var
      real*8 MatCenter(Nmat,4),xdl,ydl,zdl,xcen,ycen,zcen
      
      
      ! Rfh
      call para_range(1,maxnhwdata,nprocs,myrank,istart,iend)
      ! Avoid multipling error when the integer is too huge.
      do i=istart,iend
      !do i=1,maxnhwdata
          Rfh(:,i)=0
          do j=1,nmat
              sumRfh=0.
              
              xdl=MatCenter(j,2)
              ydl=MatCenter(j,3)
              !zdl=MatCenter(j,4)
              
              ! Avoid multipling error when the integer is too huge.
              !kk=0
              !m=mod(j-1,3) ! remainder 
              !k=(j-1-m)/3
              !do ii=1,2
              !    kk=kk+j*k
              !enddo
              !kk=kk+j*(k+m)
              !kk=kk/2
              
              tmpJ=Jfh(j,i)
              do n=1,j-1
                  xcen=MatCenter(n,2)
                  ycen=MatCenter(n,3)
                  !zcen=MatCenter(n,4)
                 covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &        cx,cy,var,model)
    !              covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
    ! &        cx,cy,cz,var,model)
                  
                  ! Avoid multipling error when the integer is too huge.
                  sumRfh=sumRfh+Jfh(n,i)*covmod_tmp !Jfh*Rffr, Rffr: left diagnoal term
				!kk2=kk+n
                  !sumRfh=sumRfh+Jfh(n,i)*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
				!sumRfh=sumRfh+Jfh(n,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
                  
				Rfh(n,i)=Rfh(n,i)+tmpJ*covmod_tmp !Jfh*Rffr, Rffr: right diagnoal term
				!Rfh(n,i)=Rfh(n,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: right diagnoal term
				!Rfh(n,i)=Rfh(n,i)+Jfh(j,i)*Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: right diagnoal term
              enddo
              Rfh(j,i)=Rfh(j,i)+sumRfh
              
              
              xcen=MatCenter(j,2)
              ycen=MatCenter(j,3)
    !          zcen=MatCenter(j,4)
              covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &        cx,cy,var,model)
    !          covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
    ! &        cx,cy,cz,var,model)
              
              ! Avoid multipling error when the integer is too huge.
              Rfh(j,i)=Rfh(j,i)+tmpJ*covmod_tmp !Jfh*Rffr, Rffr: left diagnoal term
              !kk2=kk+j
              !Rfh(j,i)=Rfh(j,i)+tmpJ*Rffr(kk2) !Jfh*Rffr, Rffr: left diagnoal term
              !Rfh(j,i)=Rfh(j,i)+Jfh(j,i)*Rffr(j*(j-1)/2+j) !Jfh*Rffr, Rffr: left diagnoal term
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh,nmat,maxnhwdata,maxnhwdata)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      !if(myrank==0) then
      !    call cpu_time(tend)
	!    write(*,*) 'Construct Rfh Done.',(tend-tstart)/60,'min'
      !endif
      
	return
      endsubroutine
      Subroutine CrossRfh6(nmat,Jfh,maxnhwdata,Rfh,MatCenter,
     c cx,cy,cz,var,model,nprocs,myrank)
	implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer i,j,k,m,n
	
	integer nmat,maxnhwdata
	real*8 Rfh(nmat,maxnhwdata),Jfh(nmat,maxnhwdata)
      
      real*8 tstart,tend
      
      integer model
      real*8 covmod,covmod_tmp,cx,cy,cz,var
      real*8 MatCenter(Nmat,4),xdl,ydl,zdl,xcen,ycen,zcen
      
      real*8 Rfh2(maxnhwdata,nmat),Rff(nmat)
      
      
      ! Rfh
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do i=istart,iend
      !do i=1,nmat
          xdl=MatCenter(i,2)
          ydl=MatCenter(i,3)
          zdl=MatCenter(i,4)
          
          do n=1,nmat
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              zcen=MatCenter(n,4)
             covmod_tmp=covmod(xcen,xdl,ycen,ydl,
     &        cx,cy,var,model)
    !          covmod_tmp=covmod_3D(xcen,xdl,ycen,ydl,zcen,zdl,
    ! &        cx,cy,cz,var,model)
              
              Rff(n)=covmod_tmp
          enddo
          
          Rfh2(:,i)=0
          do j=1,maxnhwdata
              do n=1,nmat
                  Rfh2(j,i)=Rfh2(j,i)+Jfh(n,j)*Rff(n)
              enddo
           enddo   
      enddo
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_pms(nprocs,Rfh2,maxnhwdata,nmat,nmat)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      Rfh(:,:)=transpose(Rfh2(:,:))
      
	return
      endsubroutine
********************************************************************************
********************************************************************************
      subroutine fft(tmp_h,nmat,isign,h_comp,ncomp)
      implicit none
      
      ! isign
      !    1: fft
      !   -1: inv fft
      ! nmat: data length
      integer i,j,k,m
      integer nmat_fft
      real*8 h(4*nmat),amp_comp(ncomp),amp
      
      integer nmat,isign,ncomp
      real*8 tmp_h(nmat),h_comp(ncomp,3)
      
      
      ! Power of 2
      do i=1,30
          if(2**i<nmat .and. nmat<=2**(i+1)) then
              nmat_fft=2**(i+1)
              exit
          endif
      enddo
      
      ! Number of largest spectrum to be stored
      !ncomp=80
      
      if(isign==1) then
          ! Compression
          
          ! Data
          ! Fullfill datalength to power of 2 with zero
          ! Imaginary part
          h(:)=0
          ! Real part
          do i=1,nmat
              j=2*i-1
              h(j)=tmp_h(i)
          enddo
      
          ! FFT
          call four1(h,nmat_fft,isign)
      
          ! Compression
          amp_comp(:)=0
          ! Amplitude spectrum
          do i=1,nmat_fft
              m=2*i-1
              !freq=real((i-1))/real(nmat_fft) ! Frequency
              !period=1/freq ! Period
              amp=sqrt(h(m)**2+h(m+1)**2)/(nmat_fft/2) ! Amplitude spectrum
              
      ! Printout
      !open(10,file='spectrum.dat')
      !write(10,*) h(m),h(m+1)
      !close(10)
      
              do k=1,ncomp
                  ! Add
                  if(amp>amp_comp(k)) then
                      ! Sort
                      do j=ncomp,k+1,-1
                          amp_comp(j)=amp_comp(j-1)
                          h_comp(j,1)=h_comp(j-1,1)
                          h_comp(j,2)=h_comp(j-1,2)
                          h_comp(j,3)=h_comp(j-1,3)
                      enddo
                      amp_comp(k)=amp
                      h_comp(k,1)=m
                      h_comp(k,2)=h(m)
                      h_comp(k,3)=h(m+1)
                      exit
                  endif
              enddo
          enddo
      
      elseif(isign==-1) then
          ! Decompression
              
          ! Data
          h(:)=0
          do i=1,ncomp
              j=h_comp(i,1)
              h(j)=h_comp(i,2) ! Real part
              h(j+1)=h_comp(i,3) ! Imaginary part
          enddo
          
      ! Printout
      !open(10,file='spectrum_comp.dat')
      !do i=1,nmat_fft
      !    m=2*i-1
      !   write(10,*) h(m),h(m+1)
      !enddo
      !close(10)
          
          ! Inverse FFT
          call four1(h,nmat_fft,isign)
          do i=1,2*nmat_fft
              h(i)=h(i)/nmat_fft
          enddo
          
          ! Return decompressed array
          do i=1,nmat
              j=2*i-1
              tmp_h(i)=h(j)
          enddo
          
      endif
          
      
      return
      endsubroutine fft
      
      subroutine four1(data,nn,isign)
	implicit none
	integer isign, nn
	REAL*8 data(2*nn)
      !Replaces data(1:2*nn) by its discrete Fourier transform, if isign is input as 1; 
      !or replaces data(1:2*nn) by nn times its inverse discrete Fourier transform, if isign is input as ?1.
      !data is a complex array of length nn or, equivalently, a real array of length 2*nn.
      !nn MUST be an integer power of 2 (this is not checked for!).
	integer i, istep, j, m, mmax, n
	REAL*8 tempi, tempr
	REAL*8 theta, wi, wpi, wpr, wr, wtemp ! trigonometric recurrences.
	n = 2*nn
	j = 1
	do i = 1,n,2 ! This is the bit-reversal section of the routine.
	   if(j .gt. i)then
	      tempr = data(j) ! Exchange the two complex numbers.
	      tempi = data(j+1)
	      data(j) = data(i)
	      data(j+1) = data(i+1)
	      data(i) = tempr
	      data(i+1) = tempi
	   endif
	   m = n/2
1	   if((m .ge. 2).and.(j .gt. m))then
	      j = j - m
	      m = m/2
	      goto 1
	   endif
	   j = j + m
	enddo
	mmax = 2 ! Here begins the Danielson-Lanczos section of the routine.
2	if(n .gt. mmax)then ! Outer loop executed log2 nn times.
	   istep = 2*mmax
	   theta = 6.28318530717959d0/dble(isign*mmax) ! Initialize for the trigonometric recurrence.
	   wpr = -2.d0*dsin(0.5d0*theta)**2
	   wpi = dsin(theta)
	   wr = 1.d0
	   wi = 0.d0
	   do m = 1,mmax,2 ! Here are the two nested inner loops.
	      do i = m,n,istep
		 j = i + mmax ! This is the Danielson-Lanczos formula:
		 tempr = sngl(wr)*data(j) - sngl(wi)*data(j+1)
		 tempi = sngl(wr)*data(j+1) + sngl(wi)*data(j)
		 data(j) = data(i) - tempr
		 data(j+1) = data(i+1) - tempi
		 data(i) = data(i) + tempr
		 data(i+1) = data(i+1) + tempi
	      enddo
	      wtemp = wr ! Trigonometric recurrence.
	      wr = wr*wpr - wi*wpi + wr
	      wi = wi*wpr + wtemp*wpi + wi
	   enddo
	   mmax = istep
	   goto 2 ! Not yet done.
	endif ! All done.
	return
      end
      