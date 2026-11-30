* Upon entry mean head has been calculated.
      subroutine adjoint_f(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh_zone,Jsh_zone,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     * bchflag,Joh_node,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,
     & epsv,Angnrm,
     & aflag,Jah_zone,nflag,Jnh_zone,tsflag,Jtsh_zone,trflag,Jtrh_zone,
     & nObvWellAdj,ObvWellAdj,ObvWellAdjTime,ObvWellAdjTimeAll,
     & adj_f_AllObvwell,la_AllObvwell,inversetime_AllObvwell,nts_inv,
     & Q1ms,Q2ms,Q3ms,ObvWellAdjporw,tnms,maxnhwdaet,outtim,
     & SatAdjDoneFlag,nprocs,myrank,niter,unconfined,ModDims23,
     & cc,z,
     & Covoption,nkl,Hfh,gf,lamdaf,
     & Hsh,gs,lamdas,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,PULSE,nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,mband,nelem,nts,nhwdata,
     & kprob,kstdy,iout,its,kfltyp,kode,lump,nconct,ntotal,
     & nvar,ndiag,locate,ndb,nodmat,linearpert,ids,mxprnt
	real*8 dt,p,pms,p1,cang,q,sang(nelem),x,y,epsf,avghead,
     & te,tmax,tn,timkod
      
      integer i,j,k,m,n
      integer nus,niter
      
      parameter(maxnd=20000)
      CHARACTER*10 STORE(2)
	character*128 string
      character*2 porw(maxnhwdata)
      REAL*8 A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,XVEC
      DIMENSION A(NNODE,MBAND),B(NNODE),
     * Cang(NELEM),
     * DECOMP(NNODE,MBAND),KODE(NNODE),
     * LOCATE(NNODE),NCONCT(NNODE,MBAND),NDIAG(NNODE),
     * Nodmat(Nelem,9),NTOTAL(NNODE),
     * P(NNODE),PVEC(NNODE),P1(NNODE),Q(NNODE),QVEC(NNODE),
     * RVEC(NNODE),SVEC(NNODE),TE(NELEM),TN(NNODE),
     * X(NNODE),XVEC(NNODE),Y(NNODE),pms(nnode,nts_inv)

      real*8 pg(8),adj(8),elapsed,timef
      real*8 adj_f(nnode,nts_inv),adj_0(nnode)
      
      real*8 Jfh(nelem,maxnhwdaet)
	real*8 Jsh(nelem,maxnhwdaet)
      real*8 Jah(nelem,maxnhwdaet)
      real*8 Jnh(nelem,maxnhwdaet)
      real*8 Jtsh(nelem,maxnhwdaet)
      real*8 Jtrh(nelem,maxnhwdaet)
      
      real*8 hdata(maxnhwdata,2)
      real*8 pmsic(nnode)
      integer lochdata,lhdata(maxnhwdata),TIME

!	storage variables
	integer ntt,la,nfor
      
      logical found
      integer kk,ne,nn,nt
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499)   !yu-li changes from 100 to current number. Should be larger than "numtim". 
	real*8 otime(1499)                             !yu-li changes from 100 to current number. Should be larger than "numtim". 
	character*2 notype(maxnhwdaet)
      
      real*8 timehdata(maxnhwdata)
	real*8 dtmul,dtmax,toltime,ddt,tdt
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),
     * inversetime(nts_inv),fortime(nts)
      
      integer nmat,MatGridNum  !Rubin
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Jfh_zone(nmat,maxnhwdata)
      real*8 Jsh_zone(nmat,maxnhwdata)
      real*8 Jah_zone(nmat,maxnhwdata)
      real*8 Jnh_zone(nmat,maxnhwdata)
      real*8 Jtsh_zone(nmat,maxnhwdata)
      real*8 Jtrh_zone(nmat,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph_node(nnode_pump*ntpump,maxnhwdata)
      real*8 Jph(nnode*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      integer mm
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Printout well into tecplot format
      Integer kct,NNodeMat,NodMatMat(nmat,9)
      
      ! Adjoint state variable. yu-li 2016.07.26 start
      ! Since adj is independent with head in fully saturated flow
      ! (thus is uncorrelated with pumping rate and location),
      ! if stress 2 includes the same obwell as in stress 1,
      ! we could directly use the adj calculated in stress 1  
      ! and save some computation time. yu-li 2016.07.26
      integer nts_inv
      integer nObvWellAdj,ObvWellAdj(nObvWellAdj)
      integer la_AllObvwell(nObvWellAdj)
      real*8 ObvWellAdjTime(nObvWellAdj)
      real*8 ObvWellAdjTimeAll(maxnhwdata,nObvWellAdj)
      real*8 inversetime_AllObvwell(nts_inv+2,nObvWellAdj)
      real*8 adj_f_AllObvwell(nnode,(nts_inv+2),nObvWellAdj)
      character*2 ObvWellAdjporw(nObvWellAdj)
      integer SatAdjDoneFlag
      ! Adjoint state variable. yu-li 2016.07.26 end
      
      ! Flux observed data
      integer maxnhwdaet
      real*8 outtim(maxnhwdaet)
      real*8 Q1(nnode),Q2(nnode)
      real*8 Q1ms(nnode,maxnhwdaet)
      real*8 Q2ms(nnode,maxnhwdaet)
      real*8 Q3ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      ! fft
      real*8 Rffr_fft(maxnhwdata,3,nmat),Rffr_spec(maxnhwdata,3),
     & tmp_Jfh(maxnhwdata),period,amp(nmat),phase(nmat),TimeLag(nmat),
     & tmp
      
      real*8 time_start,time_end
      
      DATA STORE/'CONSISTENT','    LUMPED'/
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,nnode_BCH,ntBCH,
     & node_to_be_est_BCH(nnode_BCH)
      real*8 BCHt(maxnd),
     & Joh_node(nnode_BCH*ntBCH,maxnhwdata),
     & Joh(nnode*ntBCH,maxnhwdata)
      real*8 epsv,Angnrm(nnode)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! KLE
      integer nkl
      real*8 Jfh_zone2(nmat,maxnhwdaet)
	real*8 Jsh_zone2(nmat,maxnhwdaet)
      real*8 Jah_zone2(nmat,maxnhwdaet)
      real*8 Jnh_zone2(nmat,maxnhwdaet)
      real*8 Jtsh_zone2(nmat,maxnhwdaet)
      real*8 Jtrh_zone2(nmat,maxnhwdaet)
      real*8 Hfh(maxnhwdata,nkl),gf(nmat,nkl),lamdaf(nkl)
      real*8 Hsh(maxnhwdata,nkl),gs(nmat,nkl),lamdas(nkl)
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! Adjoint mode
      integer AdjMode
      
      ! Tracer
      integer iflag,Nodel(Nnode,64),Kodec(nnode)
      real*8 Conc(nnode),Concp(nnode),Concpn(nnode),Cs(nnode),
     & Solflx(nnode),cms(nnode,nts_inv),
     & Xic,Epsc,PULSE
      real*8 Q1_tmp2(nnode),Q2_tmp2(nnode),Q1_tmp3(nnode),Q2_tmp3(nnode)
      
      character*20 VariableName
      
      ! Rffr option
      integer Covoption
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      
*
* Time integration factor is fully implicit for adjoint calculation
* Mean Head is pms.
      
      if(niter==0) then
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          if(myrank==0) call cpu_time(time_start)
      endif
      
      if(kprob.eq.1)then
         KSTDY=1
         dt=1
      elseif(kprob.eq.2)then
         kstdy=0
      elseif(kprob.eq.3) then
         KSTDY=1
      elseif(kprob.eq.4) then
         kstdy=0
      endif
      
* The scheme is to set the time step for the adjoint state 
* calculation using the MMOC3 positive TIMKOD option.
* Then pressure/water data collection times are moved to the 
* nearest time step.  Thus it's a good idea to set TIMKOD such 
* that the calculated times land on data collection times
      
      !!! Need to put this part into adj integration for other shapes of element
      if(ModDims23==2) nus=4
	!IF(Nodmat(nelem,3)==Nodmat(nelem,4) .OR. NODMAT(nelem,4).EQ.0) NUS=3
      if(ModDims23==3) nus=8
      !IF(Nodmat(nelem,6) .EQ. Nodmat(nelem,7)) NUS=6
	!IF(Nodmat(nelem,4) .EQ. Nodmat(nelem,5)) NUS=4 
      
      DO I=1,NNODE
         B(I)=0.
      enddo
 
      !goto 7777
      ! Check whether use fully sat. code or not.
      ! Estimate unsat. parameters.
    !  if(aflag==1 .or. nflag==1 .or. 
    ! &   tsflag==1 .or. trflag==1) goto 7778
      if(aflag==1 .or. nflag==1 .or. trflag==1) goto 7778
      
      ! Measurements contain scalar flux.
      !do i=1,nObvWellAdj
      !    if(ObvWellAdjporw(i)=='q') goto 7778
      !enddo
      do i=1,maxnhwdata
          if(porw(i)=='q') goto 7778
      enddo
      
      ! If the domain is horizontal unconfined aquifer
      if(kfltyp==0 .and. unconfined==1) goto 7778
      ! Use confine aquifer code to approximate. Yu-Li 2017.10.28
      !if(kfltyp==0 .and. unconfined==1) continue
      
      ! Pressure head < 0.
      do i=1,nfor
          do j=1,nnode
              if(pms(j,i)<0) goto 7778
          enddo
      enddo
      
      ! Concentration
      !!! Need to modify
      do i=1,maxnhwdata
          if(porw(i)=='c') goto 7782
      enddo
      
      ! Save storage
      !if(nctimes==1) goto 7777
      
      !goto 7777
      open(777,file='function.dat')
      read(777,*) !ModDims23       ! 2: 2-D. 3: 3-D.
      read(777,*) !unconfined      ! 1: unconfined. 0: confined.
      read(777,*) !ForParaFlag     ! 0: nctimes parallel. 1: solver parallel.
      read(777,*) i,AdjMode       ! PertAdj
                                  ! 0: Pert. 1: Adj.
                                  ! AdjMode
                                  ! 1: FullySatAdjoint1
                                  ! 2: FullySatAdjoint2
                                  ! 3: VariableSatAdjoint
      close(777)
      if(AdjMode==1) then
          continue
      elseif(AdjMode==2) then
          goto 7777
      elseif(AdjMode==3) then
          goto 7778
      endif
!-------------------------------------------------------------------
      ! Fully saturated flow start
      ! Solve forward (number of observation well) times.
      ! Solve forward nobwell times.
      ! Dealing with the scenario when the sources and sinks are the only differences 
      ! between pumping events.
      ! Dealing with the scenario when dt and tmax are identical 
      ! between pumping events.
      call FullySatAdjoint1(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     * bchflag,Joh,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,epsv,Angnrm,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nObvWellAdj,ObvWellAdj,ObvWellAdjTime,ObvWellAdjTimeAll,
     & adj_f_AllObvwell,la_AllObvwell,inversetime_AllObvwell,nts_inv,
     & Q1ms,Q2ms,ObvWellAdjporw,tnms,maxnhwdaet,outtim,SatAdjDoneFlag,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
      goto 7779
      ! Fully saturated flow end
7777  continue      
      ! Fully saturated flow start
      ! Solve forward (number of observation well)*(number of pumping event) times.
      ! Solve forward nobwell*nctimes times.
      ! Dealing with the scenario when the sources and sinks are not the only differences 
      ! between pumping events.
      ! Dealing with the scenario when dt and tmax are different 
      ! between pumping events.
      call FullySatAdjoint2(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     * fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
      goto 7779
      ! Fully saturated flow end
      
7778  continue
      ! Variable saturated flow start
      ! Solve forward (number of observation)*(number of pumping event) times.
      ! Solve forward maxnhwdata*nctimes times.
      ! Dealing with the scenario when flow is unsaturated or 
      ! have scalar flux measurements.
      call VariableSatAdjoint(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     * fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
      goto 7779
      ! Variable saturated flow end
      
7782  continue
      ! Tracer
      call VariableSatAdjoint_Tracer(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     * fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nts_inv,
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,Epsv,PULSE,Angnrm,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
7779  continue
!*********calculate transient Jph (h: Pressure head; p: pumping )
      ! Solve fully sat transient Jph
      ! Steady state Jph is in FullySatAdjoint()
      if(pflag==1 .and. kstdy/=1) then
          continue
      else
          goto 7780
      endif
      
      if(fflag/=1 .and. sflag/=1 .and. 
     &     aflag/=1 .and. nflag/=1 .and. tsflag/=1 .and. trflag/=1 .and.
     &     kct/=1) then
        ! No need to calculate Jph again if K and Ss do not change.
      else
          if(niter==0) call printmessage('Calculate Jph')
      call FullySatAdjointTransientJph(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * 
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * 1,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & epsv,Angnrm,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
      endif   ! End of if(fflag/=1 .and. sflag/=1 .and. aflag/=1 .and. nflag/=1 .and. kct/=1) then
      
7780  continue
!*********calculate transient Joh (h: Pressure head; o: boundary head )
      ! Solve fully sat transient Joh
      ! Steady state Joh is in FullySatAdjoint()
      if(bchflag==1 .and. kstdy/=1) then
          if(myrank==0) then
              if(niter==0) call printmessage('Calculate Joh')
          endif
      else
          goto 7781
      endif
      
      ! Need to modify to the parallel version.
      ! a) time.dat are identical between stresses
      ! b) time.dat are differnet between stresses
      call FullySatAdjointTransientJph(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * 
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * 2,Joh,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,kct,
     & epsv,Angnrm,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
      
7781  continue
      
      !! fft
      kk=0
      if(kk==1) then
      kk=1 ! Number of dominant frequencies
      ! Power of 2
      do k=1,30
          if(2**k<maxnhwdata .and. maxnhwdata<=2**(k+1)) then
              mm=2**(k+1) ! Data length
              exit
          endif
      enddo
      do n=1,2
        do i=1,nmat
          if(n==1) tmp_Jfh(:)=Jfh(i,:)
          if(n==2) tmp_Jfh(:)=Jsh(i,:)
          call fft(tmp_Jfh,maxnhwdata,1,Rffr_spec,maxnhwdata)
          !Rffr_fft(:,:,i)=Rffr_spec(:,:)
          
          !if(i==201) then
          !open(777,file='Jfh_201.dat')
          !do j=1,maxnhwdata
          !    write(777,'(3(2XF13.9))') (Rffr_spec(j,k),k=1,3)
          !enddo
          !close(777)
          !endif
          
          ! Calculate period
          if(i==1) then
              period=0
              do j=1,kk*2
                  k=j
                  if(Rffr_spec(1,1)==1) k=k+1
                  tmp=Rffr_spec(k,1)
                  if(tmp<=mm) period=period+mm*2/(tmp-1) ! Period
              enddo
              period=period/kk*(timehdata(2)-timehdata(1)) ! [T/cycle]
          endif
          
          ! Calculate amplitude and phase spectrums
          amp(i)=0
          phase(i)=0
          
          ! Avoid infinite frequency
          k=1
          do m=1,20
              if(Rffr_spec(k,1)<=3 .or. Rffr_spec(k,1)>=2*mm-3) then
                  k=k+1
              else
                  exit
              endif
          enddo
          do j=k,k-1+kk*2
              tmp=Rffr_spec(j,1)
              if(tmp<=mm) then
            ! Amplitude spectrum
            amp(i)=amp(i)+
     & sqrt(Rffr_spec(j,2)**2+Rffr_spec(j,3)**2)/(mm/2)
            
            ! Phase spectrum
            tmp=Rffr_spec(j,2)/sqrt(Rffr_spec(j,2)**2+Rffr_spec(j,3)**2)
            tmp=acos(tmp)
            
            ! Adjust to the correct quadrant
            !if(Rffr_spec(j,2)>=0 .and. Rffr_spec(j,3)>=0) then
            !    tmp=tmp ! The first quadrant
            !elseif(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)>=0) then
            !    tmp=tmp ! The second quadrant
            !elseif(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)<0) then
            if(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)<0) then
                tmp=2*3.1415926-tmp ! The third quadrant
            elseif(Rffr_spec(j,2)>=0 .and. Rffr_spec(j,3)<0) then
                tmp=2*3.1415926-tmp ! The fourth quadrant
            endif
            
            !! Adjust if should be more than 2pi
            !if(j>1) then
            !if(tmp+2<phase(i)/(j-1) .or. tmp>phase(i)/(j-1)+2) then
            !    tmp=tmp+2*3.1415926
            !endif
            !endif
            phase(i)=phase(i)+tmp
              endif
          enddo
          
          amp(i)=amp(i)/kk ! [L]
          phase(i)=phase(i)/kk ! [rad]
          TimeLag(i)=phase(i)/2/3.1415926*period ! [T]
        enddo
      
          ! Printout in tecplot form
      if(n==1) open(777,file='Jfh_fft.dat')
      if(n==2) open(777,file='Jsh_fft.dat')
      write(777,*) 'Title=""'
      
      ! 1D
    !  write(777,*) 'Variables="element.",',
    ! & '"Amplitude Spectrum","Phase Spectrum","Time Lag"'
    !  write(777,*) 'Zone T=""'
    !  do j=1,nmat
    !      write(777,'(I,4(1XF15.10))') j,amp(j),phase(j),TimeLag(j)
    !  enddo
      
      ! 2D
      write(777,'(A,A)') 
     &  'Variables="x","y",',
     & '"Amplitude Spectrum","Phase Spectrum","Time Lag"'
      write(777,
     &  '(A,3XI7,3XA4,3XI7,3XA)') 
     &  'zone T= "", n=',NNode,', e=',nmat,
     &  ', datapacking=block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
      
      do j=1,NNode
          write(777,*) X(j)
      enddo    
      do j=1,NNode
          write(777,*) Y(j)
      enddo
      do j=1,nmat
          write(777,*)amp(j)
      enddo
      do j=1,nmat
          write(777,*)phase(j)
      enddo
      do j=1,nmat
          write(777,*)TimeLag(j)
      enddo
      DO j=1,nmat
          WRITE(777,*) (NodMat(j,k),k = 1,4)
      ENDDO
         
      close(777) 
      
      open(777,file='Jfh.dat')
      do i=1,nmat
          write(777,*) amp(i)
      enddo
      close(777)
      enddo
      endif
      ! Printout in matrix form
      !open(777,file='Jfh.dat')
      !do i=1,nmat
      !    write(777,'(<maxnhwdata>(2XF13.9))') (Jfh(i,k),k=1,maxnhwdata)
      !enddo
      !close(777) 
      !open(777,file='Jsh.dat')
      !do i=1,nmat
      !    write(777,'(<maxnhwdata>(2XF13.9))') (Jsh(i,k),k=1,maxnhwdata)
      !enddo
      !close(777)if(myrank/=0) return
      
            ! Printout Jfh
    !        if(myrank==0) then
    !        if(fflag==1) then
    !          VariableName='Jfh'
    !          mm=0
    !          do i=1,nobwell
    !            write(nstr,*) noloc(i)
    !            open(unit=61,file='Jfh'//trim(adjustl(nstr))//'.dat')
    !            call writeres_element(x,y,nodmat,nelem,nnode,
    ! *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh(:,ndb+mm),
    ! &timehdata(ndb+mm),notime(i),61,VariableName)
    !            tmp_Nelsrc(1,:)=0
    !            tmp_Nelsrc(1,:)=Nelsrc(kct,:)
    !            call well_tecplot_geometry(Nsourc(1),noloc(i),
    ! &              1,max_nsourc,x,y,Nnode,max_nhead,
    ! &              tmp_Nelsrc,1,ids,61)
    !            close(61)
    !            mm=mm+notime(i)
    !          enddo
    !        endif
    !        endif
!************************************************************      
      ! zone    Rubin 
      if(Covoption==1) then
      ! KLE
      if(nmat==nelem) then
          if(fflag==1) Jfh_zone2(:,:)=Jfh(:,:)
          if(sflag==1) Jsh_zone2(:,:)=Jsh(:,:)
      else
        if(ModDims23==2) then
          if(fflag==1) call SumJfh2(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone2)
          if(sflag==1) call SumJfh2(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jsh,Jsh_zone2)
        else
          if(fflag==1) call SumJfh2_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone2)
          if(sflag==1) call SumJfh2_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jsh,Jsh_zone2)
        endif
      endif
      
      ! Calculate H
      !call cpu_time(time_start)
      if(fflag==1) call JtoH2(nkl,maxnhwdata,nmat,nhwdata,ndb,
     & Hfh,Jfh_zone2,gf,lamdaf,nprocs,myrank)
      if(sflag==1) call JtoH2(nkl,maxnhwdata,nmat,nhwdata,ndb,
     & Hsh,Jsh_zone2,gs,lamdas,nprocs,myrank)
      !call cpu_time(time_end)
      !write(*,*) (time_end-time_start),'sec'
      
    !  if(myrank== 0) then
    !  open(777,file='Jfh.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdaet>(2XF19.13))') 
    ! & (Jfh_zone2(i,k),k=1,maxnhwdaet)
    !  enddo
    !  close(777)
    !  open(777,file='Jsh.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdaet>(2XF19.13))') 
    ! & (Jsh_zone2(i,k),k=1,maxnhwdaet)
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
      
      elseif(Covoption==2 .or. Covoption==3) then
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.
      if(nmat==nelem) then
        if(fflag==1) Jfh_zone(:,ndb:ndb+nhwdata-1)=Jfh(:,:)
        if(sflag==1) Jsh_zone(:,ndb:ndb+nhwdata-1)=Jsh(:,:)
      else
        if(ModDims23==2) then
          if(fflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
          if(sflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jsh,Jsh_zone)
          if(aflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jah,Jah_zone)
          if(nflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jnh,Jnh_zone)
          if(tsflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jtsh,Jtsh_zone)
          if(trflag==1) call SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jtrh,Jtrh_zone)
        else
          if(fflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
          if(sflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jsh,Jsh_zone)
          if(aflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jah,Jah_zone)
          if(nflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jnh,Jnh_zone)
          if(tsflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jtsh,Jtsh_zone)
          if(trflag==1) call SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jtrh,Jtrh_zone)
        endif
      endif
      
      ! Zone sensi
    !  if(ModDims23==2) then
    !      if(fflag==1) call SumJfhzone(nhwdata,maxnhwdata,nmat,nelem,
    ! & ndb,nodmat,NodMatMat,Jfh_zone)
    !  else
    !      if(fflag==1) call SumJfhzone_3D(nhwdata,maxnhwdata,nmat,nelem,
    ! & ndb,nodmat,NodMatMat,Jfh_zone)
    !  endif
      
          ! Estimate pumping yuli 2016.05.17
          if(pflag==1) then 
              !call SumJfh(nhwdata,maxnhwdata,nnode_pump*ntpump,nelem,
   !  & ndb,nodmat,Jph,Jph_node)
            do i=1,nhwdata
              do j=1,nnode_pump*ntpump
                Jph_node(j,i+ndb-1)=0.
              enddo
            enddo
            do i=1,nhwdata
              do k=1,ntpump
                do j=1,nnode_pump
                  m=(k-1)*nnode_pump+j
                  n=(k-1)*nnode+node_to_be_est_pump(j)
                  Jph_node(m,i+ndb-1) =  
     c            Jph_node(m,i+ndb-1) + Jph(n,i)
                enddo
              enddo
            enddo
          endif
          ! Estimate boundary head yuli 2017.10.16
          if(bchflag==1) then 
              !call SumJfh(nhwdata,maxnhwdata,nnode_pump*ntpump,nelem,
   !  & ndb,nodmat,Jph,Jph_node)
            do i=1,nhwdata
              do j=1,nnode_BCH*ntBCH
                Joh_node(j,i+ndb-1)=0.
              enddo
            enddo
            do i=1,nhwdata
              do k=1,ntBCH
                do j=1,nnode_BCH
                  m=(k-1)*nnode_BCH+j                 ! Order in Joh
                  n=(k-1)*nnode+node_to_be_est_BCH(j) ! Order in Joh_node
                  Joh_node(m,i+ndb-1) =  
     c            Joh_node(m,i+ndb-1) + Joh(n,i)
                enddo
              enddo
            enddo
          endif
          
    !  open(777,file='Jfh.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdata>(2XF13.9))') 
    ! & (Jfh_zone(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
    !  open(777,file='Jfh.dat')
    !  write(777,'(<nmat>(2XF16.9))') 
    ! & (Jfh_zone(i,1),i=1,nmat)
      !close(777)
      !open(777,file='Jph_node.dat')
      !do i=1,nnode_pump*ntpump
      !    write(777,'(100(2XF10.6))') (Jph_node(i,k),k=1,maxnhwdata)
      !enddo
      !close(777)
      !open(777,file='Joh_node.dat')
      !do i=1,nnode_BCH*ntBCH
      !    write(777,'(100(2XF10.6))') (Joh_node(i,k),k=1,maxnhwdata)
      !enddo
      !close(777)
      
      endif
      
      if(niter==0) then
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          if(myrank==0) then
              call cpu_time(time_end)
              write(string,*) 
     & 'Stress ',kct,' takes',(time_end-time_start)/60,'min'
              call printmessage(string)
              call printmessage_5(trim(adjustl(string)))
          endif
      endif
      
      return
      endsubroutine adjoint_f
!********************************************************************************!
!********************************************************************************! 
      subroutine Find_adjoint_data(hdata,porw,timehdata,ndb,nhwdata,
     & maxnhwdata,kprob,nobwell,noloc,notime,nob,notype,maxnhwdaet)
      implicit none
      
      ! Variable for adjoint calculation
      integer ndb,maxnhwdata,nhwdata,kprob
      real*8 hdata(maxnhwdata,2),timehdata(maxnhwdata)
      character*2 porw(maxnhwdata)
      
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),   !yu-li changes from 100 to current number. Should be larger than "numtim". 
     & nob(maxnhwdaet,1499),maxnhwdaet             !yu-li changes from 100 to current number. Should be larger than "numtim".
	character*2 notype(maxnhwdaet)
      
	integer loc,nit,ntemp
      real*8 otime
	logical found
      character*2 otype
      
      integer i,k,nn
      
      !if(kprob==1 .or. kprob==3 ) return ! Steady state
      ! Transient state.
      nobwell=1                   ! nobwell: Number of noloc.
      noloc(1)=nint(hdata(ndb,1)) ! noloc(:): Node number.
                      ! Non-redundant observed node number and data type.
                      ! If have 2 obwells and each of obwell has 3 kinds of data type,
                      ! nobwell will be 6.
      notime(1)=1 ! notime(:): Number of observed time of noloc.
      nob(1,1)=1
      notype(1)=porw(ndb) ! notype: observed data type of noloc.
      do i=2,nhwdata
          found=.false.
          otime=timehdata(i-1+ndb)
          loc=nint(hdata(i-1+ndb,1))
          otype=porw(i-1+ndb)
          do k=1,nobwell
              ! Check whether is repeated well location.
              if(loc==noloc(k) .and. otype==notype(k)) then
                  nn=k
                  found=.true.
                  exit
              endif
          enddo
          if(found) then ! If found == true.
              ! If repeated well location.
              nit=i
              do k=1,notime(nn)
                  ! If recorded time is larger
                  if( timehdata(nob(nn,k)-1+ndb)>otime) then
                      otime=timehdata(nob(nn,k)-1+ndb) ! otime: longest time.
                      ntemp=nob(nn,k)
                      nob(nn,k)=nit
                      nit=ntemp
                  endif
              enddo
              notime(nn)=notime(nn)+1 ! Number of time in a well.
              nob(nn,notime(nn))=nit
          else ! If found == false.
              ! If new well location.
              nobwell=nobwell+1 ! nobwell: Number of noloc.
              notime(nobwell)=1 ! notime(:): Number of observed time of single non-redundant obwell.
              noloc(nobwell)=loc ! noloc(:): Non-redundant observed node number.
              nob(nobwell,1)=i ! nob(2,1)=3 means the 2nd non-redundant observed well 
                               ! the 1st observed time is the (ndb+3)th data in hdata(:,2).
              notype(nobwell)=otype ! notype: observed data type of noloc.
          endif
      enddo

      return
      endsubroutine Find_adjoint_data

      ! Remove repeated recorded time
      subroutine Find_adjoint_data2(hdata,porw,timehdata,ndb,nhwdata,
     & maxnhwdata,kprob,nobwell,noloc,notime,nob,notype,maxnhwdaet)
      implicit none
      
      ! Variable for adjoint calculation
      integer ndb,maxnhwdata,nhwdata,kprob
      real*8 hdata(maxnhwdata,2),timehdata(maxnhwdata)
      character*2 porw(maxnhwdata)
      
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),   !yu-li changes from 100 to current number. Should be larger than "numtim". 
     & nob(maxnhwdaet,1499),maxnhwdaet             !yu-li changes from 100 to current number. Should be larger than "numtim".
	character*2 notype(maxnhwdaet)
      
	integer loc,nit,ntemp
      real*8 otime
	logical found
      character*2 otype
      
      real*8 obstime_tmp(maxnhwdaet,maxnhwdaet)
      logical timefound
      
      integer i,k,nn
      
      !if(kprob==1 .or. kprob==3 ) return ! Steady state
      ! Transient state.
      nobwell=1                   ! nobwell: Number of noloc.
      noloc(1)=nint(hdata(ndb,1)) ! noloc(:): Node number.
                      ! Non-redundant observed node number and data type.
                      ! If have 2 obwells and each of obwell has 3 kinds of data type,
                      ! nobwell will be 6.
      notime(1)=1 ! notime(:): Number of observed time of noloc.
      nob(1,1)=1
      notype(1)=porw(ndb) ! notype: observed data type of noloc.
      obstime_tmp(1,1)=timehdata(ndb) ! Avoid repeated obs time
      do i=2,nhwdata
          found=.false.
          timefound=.false.
          otime=timehdata(i-1+ndb)
          loc=nint(hdata(i-1+ndb,1))
          otype=porw(i-1+ndb)
          do k=1,nobwell
              ! Check whether is repeated well location.
              if(loc==noloc(k) .and. otype==notype(k)) then
                  nn=k
                  found=.true.
                  exit
              endif
          enddo
          if(found) then ! If found == true.
              ! If repeated well location.
              nit=i
              do k=1,notime(nn)
                  ! Check whether is repeated recorded time.
                  if(otime==obstime_tmp(k,nn)) then
                      timefound=.true.
                      exit
                  endif
                  
                  ! If recorded time is larger
                  if( timehdata(nob(nn,k)-1+ndb)>otime) then
                      otime=timehdata(nob(nn,k)-1+ndb) ! otime: longest time.
                      ntemp=nob(nn,k)
                      nob(nn,k)=nit
                      nit=ntemp
                  endif
              enddo
              if(timefound==.false.) then
                  notime(nn)=notime(nn)+1 ! Number of time in a well.
                  nob(nn,notime(nn))=nit
                  obstime_tmp(k,nn)=otime
              endif
          else ! If found == false.
              ! If new well location.
              nobwell=nobwell+1 ! nobwell: Number of noloc.
              notime(nobwell)=1 ! notime(:): Number of observed time of single non-redundant obwell.
              noloc(nobwell)=loc ! noloc(:): Non-redundant observed node number.
              nob(nobwell,1)=i ! nob(2,1)=3 means the 2nd non-redundant observed well 
                               ! the 1st observed time is the (ndb+3)th data in hdata(:,2).
              notype(nobwell)=otype ! notype: observed data type of noloc.
              obstime_tmp(1,nobwell)=otime
          endif
      enddo

      return
      endsubroutine
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJfhSteady_unconfined(nnode,nelem,maxnhwdata,
     & nodmat,kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i,j,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,xk,fun
	real*8 dqdf

      REAL*8 w1,w2
      real*8 pg(8),adj(8)

      real*8 Jfh(nelem,maxnhwdata),term,dhdf
      real*8 Jfw(nelem,maxnhwdata)
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)
      
      
      do n=1,nelem
          ! Yu-Li 2016.01.11 Separate material and computational grid start.
          !m = nodmat(n,9)
          m = n
          ! Yu-Li 2016.01.11 Separate material and computational grid end.
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(nodmat(n,j),1)
              pg(j)=pms(nodmat(n,j),1)
              adj(j)=adj_f(nodmat(n,j),1)
          enddo
          avghead=avghead/real(nus)
          term=xk(avghead,m,1) ! Kx(h)
          w1=x(nodmat(n,2))-x(nodmat(n,1))
          w2=y(nodmat(n,4))-y(nodmat(n,1))
               
          ! Sensitivity dh/dlnf = -K(h)*del(adj)*del(h+z)*h
          Jfh(n,i)=term*fun(Kfltyp,pg,adj,w1,w2)*avghead ! Use avg head for simplification
      enddo
                 
      
      return
      endsubroutine SensiJfhSteady_unconfined
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJahSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jah,pms,adj_f,i,nus,nts_inv)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i,j,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,fun
	real*8 dkrdlna,DQDA

      REAL*8 w1,w2
      real*8 pg(8),adj(8)

      real*8 Jah(nelem,maxnhwdata),dhda
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)
      
      
      do n=1,nelem
          ! Yu-Li 2016.01.11 Separate material and computational grid start.
          !m = nodmat(n,9)
          m = n
          ! Yu-Li 2016.01.11 Separate material and computational grid end.
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(nodmat(n,j),1)
              pg(j)=pms(nodmat(n,j),1)
              adj(j)=adj_f(nodmat(n,j),1)
          enddo
          avghead=avghead/real(nus)
          w1=x(nodmat(n,2))-x(nodmat(n,1))
          w2=y(nodmat(n,4))-y(nodmat(n,1))
               
          ! Sensitivity dh/dlna = -dK(h)/dlna*del(adj)*del(h+z)
          Jah(n,i)=satk(1,m)*dkrdlna(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
      enddo
                 
      
      return
      endsubroutine SensiJahSteady
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJnhSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jnh,pms,adj_f,i,nus,nts_inv)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i,j,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,fun
	real*8 dkrdlnn,DQDN

      REAL*8 w1,w2
      real*8 pg(8),adj(8)

      real*8 Jnh(nelem,maxnhwdata),dhdn
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)
      
      
      do n=1,nelem
          ! Yu-Li 2016.01.11 Separate material and computational grid start.
          !m = nodmat(n,9)
          m = n
          ! Yu-Li 2016.01.11 Separate material and computational grid end.
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(nodmat(n,j),1)
              pg(j)=pms(nodmat(n,j),1)
              adj(j)=adj_f(nodmat(n,j),1)
          enddo
          avghead=avghead/real(nus)
          w1=x(nodmat(n,2))-x(nodmat(n,1))
          w2=y(nodmat(n,4))-y(nodmat(n,1))
               
          ! Sensitivity dh/dlnn = -dK(h)/dlnn*del(adj)*del(h+z)
          Jnh(n,i)=satk(1,m)*dkrdlnn(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
      enddo
                 
      
      return
      endsubroutine SensiJnhSteady
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJawSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jah,pms,adj_f,i,nus,nts_inv,lochdata)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE)

      real*8 Jah(nelem,maxnhwdata)
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)
      
      integer n,j,lochdata,ifelem
      real*8 dwrdlna,avghead
      
      ! Indirect term
      call SensiJahSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jah,pms,adj_f,i,nus,nts_inv)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(nodmat(n,j),1)
          enddo
          avghead=avghead/real(nus)
               
          ! Sensitivity dw/dlna
          Jah(n,i)=Jah(n,i)+dwrdlna(n,avghead)
          endif
      enddo
      
      
      return
      endsubroutine SensiJawSteady
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJnwSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jnh,pms,adj_f,i,nus,nts_inv,lochdata)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE)

      real*8 Jnh(nelem,maxnhwdata)
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)
      
      integer n,j,lochdata,ifelem
      real*8 dwrdlnn,avghead
      
      ! Indirect term
      call SensiJnhSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jnh,pms,adj_f,i,nus,nts_inv)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(nodmat(n,j),1)
          enddo
          avghead=avghead/real(nus)
               
          ! Sensitivity dw/dlnn
          Jnh(n,i)=Jnh(n,i)+dwrdlnn(n,avghead)
          endif
      enddo
                 
      
      return
      endsubroutine SensiJnwSteady
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJfhTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,xk,fun
	real*8 dqdf,FORWARDW

      REAL*8 w1,w2,dt
      real*8 pg(8),adj(8)

      real*8 Jfh(nelem,maxnhwdata),term,back,dhdf
      real*8 forward
      !real*8 Jfw(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne,nn
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
    
      
      do n=1,nelem
               ! Yu-Li 2016.01.11 Separate material and computational grid start.
               !m = nodmat(n,9)
               m = n
               ! Yu-Li 2016.01.11 Separate material and computational grid end.
               
* This is the i.c. t=0 term of the time integral
* This is the initial condition alteradjoint term
               do j=1,la
                    if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
                    !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                        nn=j
                        exit
                    endif
               enddo
               avghead=0.
               do j=1,nus
                  avghead=avghead+pmsic(nodmat(n,j))
                  pg(j)=pmsic(nodmat(n,j))
                  adj(j)=adj_f(nodmat(n,j),nn)
               enddo
               avghead=avghead/real(nus)
               term=xk(avghead,m,1)
               w1=x(nodmat(n,2))-x(nodmat(n,1))
               w2=y(nodmat(n,4))-y(nodmat(n,1))

               back=term*fun(Kfltyp,pg,adj,w1,w2)
               Jfh(n,ne)=back
               Jfh(n,ne)=0 ! yuli 2016.09.10 added
! Turn off by yuli 2016.05.17 start               
!               dhdf=back
!               backw=dqdf(m,avghead,dhdf)
!               Jfw(n,ne)=backw
! Turn off by yuli 2016.05.17 end
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
                do k=1,ntt
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                     adj(j)=adji(nodmat(n,j),k)
                  enddo
                  avghead=avghead/real(nus)
                  term=xk(avghead,m,1)
                  forward=term*fun(Kfltyp,pg,adj,w1,w2)
! Turn off by yuli 2016.05.17 start
!                  dhdf=forward
!                  forwardw=dqdf(m,avghead,dhdf)
! Turn off by yuli 2016.05.17 end
                  if(k/=ntt) then
                  Jfh(n,ne)=Jfh(n,ne)+dt*forward
! Turn off by yuli 2016.05.17 start
!                  Jfw(n,ne)=Jfw(n,ne)+dt*forwardw
! Turn off by yuli 2016.05.17 end
				else
				Jfh(n,ne)=Jfh(n,ne)+(inversetime(1)-otime(kk)-dt*(ntt-1))*forward
! Turn off by yuli 2016.05.17 start
!               Jfw(n,ne)=Jfw(n,ne)+(inversetime(1)-otime(kk)-dt*(ntt-1))
!     & *forwardw
! Turn off by yuli 2016.05.17 end
                  endif
               enddo   
            enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJfhTransient
!********************************************************************************!
!********************************************************************************!
      
      subroutine SensiJfhTransient_unconfined(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,xk,fun
	real*8 dqdf,FORWARDW

      REAL*8 w1,w2,dt,dt_adj(ntt)
      real*8 pg(8),adj(8)

      real*8 Jfh(nelem,maxnhwdata),term,back,dhdf
      real*8 forward
      !real*8 Jfw(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne,nn
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
    
      
      do n=1,nelem
               ! Yu-Li 2016.01.11 Separate material and computational grid start.
               !m = nodmat(n,9)
               m = n
               ! Yu-Li 2016.01.11 Separate material and computational grid end.
               
* This is the i.c. t=0 term of the time integral
* This is the initial condition alteradjoint term
               do j=1,la
                    if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
                    !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                        nn=j
                        exit
                    endif
               enddo
               avghead=0.
               do j=1,nus
                  avghead=avghead+pmsic(nodmat(n,j))
                  pg(j)=pmsic(nodmat(n,j))
                  adj(j)=adj_f(nodmat(n,j),nn)
               enddo
               avghead=avghead/real(nus)
               term=xk(avghead,m,1)
               w1=x(nodmat(n,2))-x(nodmat(n,1))
               w2=y(nodmat(n,4))-y(nodmat(n,1))

               back=term*fun(Kfltyp,pg,adj,w1,w2)
               Jfh(n,ne)=back
               Jfh(n,ne)=0 ! yuli 2016.09.10 added
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
                do k=1,ntt
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                     adj(j)=adji(nodmat(n,j),k)
                  enddo
                  avghead=avghead/real(nus)
                  term=xk(avghead,m,1)
                  forward=term*fun(Kfltyp,pg,adj,w1,w2)*avghead ! Use avg head for simplification
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forward
               enddo   
            enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJfhTransient_unconfined
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJahTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jah,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,xk,fun
	real*8 dkrdlna,DQDA,FORWARDWa
	REAL*8 FORWARDWN

      REAL*8 w1,w2,dt,dt_adj(ntt)
*
      real*8 pg(8),adj(8)

      real*8 term,backa,dhda
      real*8 Jah(nelem,maxnhwdata),forwarda
      real*8 backwa
      !real*8 Jaw(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne,nn
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      real*8 Jfh(nelem,maxnhwdata)!,Jfw(nelem,maxnhwdata)
      real*8 Jsh(nelem,maxnhwdata)!,Jsw(nelem,maxnhwdata)
      integer Lnode
      real*8 sun,dCrdlna
    
      
      do n=1,nelem
               ! Yu-Li 2016.01.11 Separate material and computational grid start.
               !m = nodmat(n,9)
               m = n
               ! Yu-Li 2016.01.11 Separate material and computational grid end.
               
* This is the i.c. t=0 term of the time integral
* This is the initial condition alteradjoint term
               do j=1,la
                    if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
                    !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                        nn=j
                        exit
                    endif
               enddo
               avghead=0.
               do j=1,nus
                  avghead=avghead+pmsic(nodmat(n,j))
                  pg(j)=pmsic(nodmat(n,j))
                  adj(j)=adj_f(nodmat(n,j),nn)
               enddo
               avghead=avghead/real(nus)
               term=xk(avghead,m,1)
               w1=x(nodmat(n,2))-x(nodmat(n,1))
               w2=y(nodmat(n,4))-y(nodmat(n,1))

          backa=satk(1,m)*dkrdlna(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
               Jfh(n,ne)=backa
               Jfh(n,ne)=0 ! yuli 2016.09.10 added
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
                do k=1,ntt
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                     adj(j)=adji(nodmat(n,j),k)
                  enddo
                  avghead=avghead/real(nus)
                  term=xk(avghead,m,1)
          forwarda=satk(1,m)*dkrdlna(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
          
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forwarda
                enddo
                
!             dC(h) dh
! C(h) term. ------*--*adj integrates in space and time
!            dln(a) dt
              Jsh(n,ne)=0.0
			do k=1,ntt
                  avghead=0.
				do j=1,nus
					Lnode =nodmat(n,j)  !node number
					if (k==1) then
						pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt_adj(k)
					else
						pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt_adj(k) !pg(j) = dh/dt
					endif
                      avghead=avghead+ppp(lnode,k)
					adj(j) = adji(Lnode,k)
				enddo ! j
                  avghead=avghead/real(nus)
	            w1=x(nodmat(n,2))-x(nodmat(n,1))
	            w2=y(nodmat(n,3))-y(nodmat(n,1))
	            
		    Jsh(n,ne)=Jsh(n,ne)-dCrdlna(n,avghead)*sun(pg,adj,w1,w2)*dt_adj(k)
              enddo !k
              
! Summing up Jah based on unsat. model   
		if (IDM(n)==0 .or. IDM(n)==2) then
			Jah(n,ne)=Jfh(n,ne)+Jsh(n,ne)
		elseif (IDM(n)==1) then
			Jah(n,ne)=Jfh(n,ne) ! alpahk
              !Jnh(n)=Jsh(n) ! alphat
		endif
              
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJahTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJnhTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jnh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead,xk,fun
	real*8 dkrdlnn,DQDN
	REAL*8 FORWARDWN

      REAL*8 w1,w2,dt,dt_adj(ntt)
      real*8 pg(8),adj(8)

      real*8 term,dhdn
      real*8 Jnh(nelem,maxnhwdata),forwardn,backn
      real*8 backwn
      !real*8 Jnw(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne,nn
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      real*8 Jfh(nelem,maxnhwdata)!,Jfw(nelem,maxnhwdata)
      real*8 Jsh(nelem,maxnhwdata)!,Jsw(nelem,maxnhwdata)
      integer Lnode
      real*8 sun,dCrdlnn
      
      
      do n=1,nelem
               ! Yu-Li 2016.01.11 Separate material and computational grid start.
               !m = nodmat(n,9)
               m = n
               ! Yu-Li 2016.01.11 Separate material and computational grid end.
               
* This is the i.c. t=0 term of the time integral
* This is the initial condition alteradjoint term
               do j=1,la
                    if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
                    !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                        nn=j
                        exit
                    endif
               enddo
               avghead=0.
               do j=1,nus
                  avghead=avghead+pmsic(nodmat(n,j))
                  pg(j)=pmsic(nodmat(n,j))
                  adj(j)=adj_f(nodmat(n,j),nn)
               enddo
               avghead=avghead/real(nus)
               term=xk(avghead,m,1)
               w1=x(nodmat(n,2))-x(nodmat(n,1))
               w2=y(nodmat(n,4))-y(nodmat(n,1))

          backn=satk(1,m)*dkrdlnn(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
               Jfh(n,ne)=backn
               Jfh(n,ne)=0 ! yuli 2016.09.10 added
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
                do k=1,ntt
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                     adj(j)=adji(nodmat(n,j),k)
                  enddo
                  avghead=avghead/real(nus)
                  term=xk(avghead,m,1)
          forwardn=satk(1,m)*dkrdlnn(m,avghead)*fun(Kfltyp,pg,adj,w1,w2)
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forwardn
               enddo
                
!             dC(h) dh
! C(h) term. ------*--*adj integrates in space and time
!            dln(a) dt
              Jsh(n,ne)=0.0
			do k=1,ntt
                  avghead=0.
				do j=1,nus
					Lnode =nodmat(n,j)  !node number
					if (k==1) then
						pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt_adj(k)
					else
						pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt_adj(k) !pg(j) = dh/dt
					endif
                      avghead=avghead+ppp(lnode,k)
					adj(j) = adji(Lnode,k)
				enddo ! j
                  avghead=avghead/real(nus)
	            w1=x(nodmat(n,2))-x(nodmat(n,1))
	            w2=y(nodmat(n,3))-y(nodmat(n,1))
	            
		    Jsh(n,ne)=Jsh(n,ne)-dCrdlnn(n,avghead)*sun(pg,adj,w1,w2)*dt_adj(k)
              enddo !k
              
! Summing up Jnh based on unsat. model   
		if (IDM(n)==0 .or. IDM(n)==2) then
			Jnh(n,ne)=Jfh(n,ne)+Jsh(n,ne)
		elseif (IDM(n)==1) then
			Jnh(n,ne)=Jsh(n,ne) ! alphat
          endif
          
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJnhTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJtshTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jtsh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead
	REAL*8 FORWARDWN

      REAL*8 w1,w2,dt,dt_adj(ntt)
*
      real*8 pg(8),adj(8)

      real*8 Jtsh(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      real*8 Jsh(nelem,maxnhwdata)
      integer Lnode
      real*8 sun,dCrdlnts
    
      
      do n=1,nelem
!             dC(h) dh
! C(h) term. ------*--*adj integrates in space and time
!            dln(ts) dt
          Jsh(n,ne)=0.0
          do k=1,ntt
              avghead=0.
              do j=1,nus
                  Lnode =nodmat(n,j)  !node number
                  if (k==1) then
                  	pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt_adj(k)
                  else
                  	pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt_adj(k) !pg(j) = dh/dt
                  endif
                  avghead=avghead+ppp(lnode,k)
                  adj(j) = adji(Lnode,k)
              enddo ! j
              avghead=avghead/real(nus)
              w1=x(nodmat(n,2))-x(nodmat(n,1))
              w2=y(nodmat(n,3))-y(nodmat(n,1))
              
		    Jsh(n,ne)=
     & Jsh(n,ne)-dCrdlnts(n,avghead)*sun(pg,adj,w1,w2)*dt_adj(k)
          enddo !k
              
          Jtsh(n,ne)=Jsh(n,ne)
          
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJtshTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJtrhTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jtrh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead
	REAL*8 FORWARDWN

      REAL*8 w1,w2,dt,dt_adj(ntt)
*
      real*8 pg(8),adj(8)

      real*8 Jtrh(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      real*8 Jsh(nelem,maxnhwdata)
      integer Lnode
      real*8 sun,dCrdlntr
    
      
      do n=1,nelem
!             dC(h) dh
! C(h) term. ------*--*adj integrates in space and time
!            dln(a) dt
              Jsh(n,ne)=0.0
			do k=1,ntt
                  avghead=0.
				do j=1,nus
					Lnode =nodmat(n,j)  !node number
					if (k==1) then
						pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt_adj(k)
					else
						pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt_adj(k) !pg(j) = dh/dt
					endif
                      avghead=avghead+ppp(lnode,k)
					adj(j) = adji(Lnode,k)
				enddo ! j
                  avghead=avghead/real(nus)
	            w1=x(nodmat(n,2))-x(nodmat(n,1))
	            w2=y(nodmat(n,3))-y(nodmat(n,1))
	            
		    Jsh(n,ne)=
     & Jsh(n,ne)-dCrdlntr(n,avghead)*sun(pg,adj,w1,w2)*dt_adj(k)
              enddo !k
              
			Jtrh(n,ne)=Jsh(n,ne)
              
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJtrhTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJawTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jah,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer j,n
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead

      REAL*8 dt

      real*8 Jah(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      integer Ifelem
      real*8 dwrdlna
      
      real*8 dt_adj(ntt)
    
      
      ! Indirect term
      call SensiJahTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jah,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+ppp(nodmat(n,j),ntt) ! or ppp(nodmat(n,j),1)?
          enddo
          avghead=avghead/real(nus)
          
          Jah(n,ne)=Jah(n,ne)+dwrdlna(n,avghead)
          endif
              
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJawTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJnwTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jnh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer j,n
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead

      REAL*8 dt
      
      real*8 Jnh(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      integer Ifelem
      real*8 dwrdlnn
      
      real*8 dt_adj(ntt)
      
      
      ! Indirect term
      call SensiJnhTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jnh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+ppp(nodmat(n,j),ntt) ! or ppp(nodmat(n,j),1)?
          enddo
          avghead=avghead/real(nus)
          
          Jnh(n,ne)=Jnh(n,ne)+dwrdlnn(n,avghead)
          endif
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJnwTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJtswTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jtsh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer j,n
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead

      REAL*8 dt

      real*8 Jtsh(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      integer Ifelem
      real*8 dwrdlnts
      
      real*8 dt_adj(ntt)
    
      
      ! Indirect term
      call SensiJtshTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtsh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+ppp(nodmat(n,j),ntt) ! or ppp(nodmat(n,j),1)?
          enddo
          avghead=avghead/real(nus)
          
          Jtsh(n,ne)=Jtsh(n,ne)+dwrdlnts(n,avghead)
              endif
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJtswTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJtrwTransient(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jtrh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer j,n
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),avghead

      REAL*8 dt

      real*8 Jtrh(nelem,maxnhwdata)
      real*8 pmsic(nnode)
      integer lochdata
	integer ntt,kk,la
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv)

      integer ne
	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      integer Ifelem
      real*8 dwrdlntr
      
      real*8 dt_adj(ntt)
    
      
      ! Indirect term
      call SensiJtrhTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtrh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      
      ! Direct term
      do n=1,nelem
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(nodmat(n,j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
          avghead=0.
          do j=1,nus
              avghead=avghead+ppp(nodmat(n,j),ntt) ! or ppp(nodmat(n,j),1)?
          enddo
          avghead=avghead/real(nus)
          
          Jtrh(n,ne)=Jtrh(n,ne)+dwrdlntr(n,avghead)
              endif
      enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJtrwTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJphSteady(nnode,maxnhwdata,adj_f,i,nts_inv,Jph)
      IMPLICIT NONE
      
      integer i,n
      integer nnode,maxnhwdata,nts_inv
      real*8 adj(8),adj_f(nnode,nts_inv)
      real*8 Jph(nnode,maxnhwdata)
      
      
      do n=1,nnode
          adj(1)=adj_f(n,1)
          Jph(n,i)=adj(1)
      enddo
          
      return
      endsubroutine SensiJphSteady
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJohSteady(nnode,maxnhwdata,adj_f,i,nts_inv,Joh,
     & Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,Mband,
     & Nconct,Ndiag,Nelem,Nodmat,Ntotal,P,Pvec,Q,Qvec,Q1,Q2,Rvec,
     & Sang,Svec,X,Xvec,Y,unconfined)
      use material
      IMPLICIT NONE
      ! Estimate boundary head yuli 2017.10.16
      
      EXTERNAL :: printmessage
      integer i
      integer j,k,n
      integer nnode,maxnhwdata,nts_inv
      real*8 adj(8),adj_f(nnode,nts_inv)
      real*8 Joh(nnode,maxnhwdata)
      
      integer Kfltyp,Kode(Nnode),Locate(Nnode),Mband,
     & Nconct(Nnode,Mband),Ndiag(Nnode),Nelem,Nodmat(Nelem,9),
     & Ntotal(Nnode)
      real*8 Angnrm(Nnode),A(Nnode,Mband),B(Nnode),Bq(Nnode),
     & Cang(Nelem),Decomp(Nnode,Mband),Epsv,
     & P(Nnode),Pvec(Nnode),Q(Nnode),Qvec(Nnode),
     & Q1(Nnode),Q2(Nnode),Rvec(Nnode),Sang(Nelem),Svec(Nnode),
     & X(Nnode),Xvec(Nnode),Y(Nnode)
      
      integer idmm,avgidm(nnode),Kfltyp_tmp
      real*8 dkrdh2
      real*8 alpha,beta,avghead,avgk(nnode),avga(nnode),avgb(nnode)
      real*8 DelAdj(nnode),DelH(nnode),adjQ(nnode),p_tmp(nnode)
      
      real*8 count(nnode)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      
C--       determine the flux field
      ! K(h)*del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adj_f(n,1)
          adjQ(n)=0
      enddo
      CALL INFLUX(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,adjQ,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adj_f(n,1)
          DelAdj(n)=0
      enddo
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,DelAdj,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(h+z)
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P,
     & Pvec,DelH,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       calculate the sensitivity
      ! Mean parameter on the node
      avgk(1:nnode)=0
      avga(1:nnode)=0
      avgb(1:nnode)=0
      avgidm(1:nnode)=0
      count(1:nnode)=0
      do j=1,nelem
          do k=1,4
              n=nodmat(j,k)
              avgk(n)=avgk(n)+satk(1,j)
              avga(n)=avga(n)+alphat(j)
              avgb(n)=avgb(n)+betat(j)
              avgidm(n)=avgidm(n)+idm(j)
              count(n)=count(n)+1
          enddo
      enddo
      do n=1,nnode
          avgk(n)=avgk(n)/count(n)
          avga(n)=avga(n)/count(n)
          avgb(n)=avgb(n)/count(n)
          avgidm(n)=avgidm(n)/count(n)
      enddo
      
      do n=1,nnode
          ! No need to store no head bc node
          ! How about initial condition uncertainty?
          if(kode(n)==1) then
      ! Kode = 0: inside node or prescribed flux boundary.
      !      = 1: prescribed head boundary.
      !      = 2: prescribed seepage face with initial pressure/total head boundary.
      !      = -2: prescribed seepage face with initial flux boundary.
      !      = -1: unit gradient boundary.
              avghead=P(n)
              alpha=avga(n)
              beta=avgb(n)
              idmm=avgidm(n)
              adj(1)=adjQ(n)+
     & avgk(n)*dkrdh2(alpha,beta,idmm,avghead)*DelAdj(n)*DelH(n)
              Joh(n,i)=-adj(1)
              
              !!!
              ! Need to add if obs node = est node, Joh=1. Both steady and transient.
          endif
      enddo
          
      return
      endsubroutine SensiJohSteady
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJohTransient(nnode,nts,nts_inv,maxnhwdata,
     & dt,tmax,ntt,kk,adj_f,adji,ne,la,inversetime,otime,
     & ntpump,Joh,tmp_Joh,
     & Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,Mband,
     & Nconct,Ndiag,Nelem,Nodmat,Ntotal,P,Pvec,Q,Qvec,Q1,Q2,Rvec,
     & Sang,Svec,X,Xvec,Y,unconfined)
      use material
      IMPLICIT NONE
      ! Estimate boundary head yuli 2017.10.16
      
      EXTERNAL :: printmessage
      integer maxnd
      parameter(maxnd=20000)
      
      integer i,j,k,n,kk,nn,gg
      integer nnode,la,ne
      integer nts,nts_inv,maxnhwdata
      real*8 dt,tmax
      real*8 adj(8),adj_f(nnode,nts_inv)
      real*8 adji(nnode,nts_inv)
      real*8 inversetime(nts_inv)
      real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      integer ntt
      
      integer ntpump
      real*8 Joh(nnode*ntpump,maxnhwdata)
      real*8 tmp_Joh(nnode*(10000+ntpump),maxnhwdata)
      
      integer Kfltyp,Kode(Nnode),Locate(Nnode),Mband,
     & Nconct(Nnode,Mband),Ndiag(Nnode),Nelem,Nodmat(Nelem,9),
     & Ntotal(Nnode)
      real*8 Angnrm(Nnode),A(Nnode,Mband),B(Nnode),Bq(Nnode),
     & Cang(Nelem),Decomp(Nnode,Mband),Epsv,
     & P(Nnode),Pvec(Nnode),Q(Nnode),Qvec(Nnode),
     & Q1(Nnode),Q2(Nnode),Rvec(Nnode),Sang(Nelem),Svec(Nnode),
     & X(Nnode),Xvec(Nnode),Y(Nnode)
      
      integer idmm,avgidm(nnode),Kfltyp_tmp
      real*8 dkrdh2
      real*8 alpha,beta,avghead,avgk(nnode),avga(nnode),avgb(nnode)
      real*8 DelAdj(nnode),DelH(nnode),adjQ(nnode),p_tmp(nnode)
      
      real*8 count(nnode)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      
      ! Mean parameter on the node
      avgk(1:nnode)=0
      avga(1:nnode)=0
      avgb(1:nnode)=0
      avgidm(1:nnode)=0
      count(1:nnode)=0
      do j=1,nelem
          do k=1,4
              n=nodmat(j,k)
              avgk(n)=avgk(n)+satk(1,j)
              avga(n)=avga(n)+alphat(j)
              avgb(n)=avgb(n)+betat(j)
              avgidm(n)=avgidm(n)+idm(j)
              count(n)=count(n)+1
          enddo
      enddo
      do n=1,nnode
          avgk(n)=avgk(n)/count(n)
          avga(n)=avga(n)/count(n)
          avgb(n)=avgb(n)/count(n)
          avgidm(n)=avgidm(n)/count(n)
      enddo
      
      if(ntpump==1) then
* This is the initial condition alteradjoint term
* This is the i.c. t=0 term of the time integral
          
          do j=1,la
              if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
              !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                  nn=j
                  exit
              endif
          enddo
C--       determine the flux field
      ! K(h)*del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adj_f(n,nn)
          adjQ(n)=0
      enddo
      CALL INFLUX(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,adjQ,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adj_f(n,nn)
          DelAdj(n)=0
      enddo
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,DelAdj,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(h+z)
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P,
     & Pvec,DelH,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       calculate the sensitivity
      do n=1,nnode
          ! No need to store no head bc node
          ! How about initial condition uncertainty?
          if(kode(n)==1) then
      ! Kode = 0: inside node or prescribed flux boundary.
      !      = 1: prescribed head boundary.
      !      = 2: prescribed seepage face with initial pressure/total head boundary.
      !      = -2: prescribed seepage face with initial flux boundary.
      !      = -1: unit gradient boundary.
              avghead=P(n)
              alpha=avga(n)
              beta=avgb(n)
              idmm=avgidm(n)
              adj(1)=adjQ(n)+
     & avgk(n)*dkrdh2(alpha,beta,idmm,avghead)*DelAdj(n)*DelH(n)
              Joh(n,ne)=-adj(1)
              Joh(n,ne)=0 ! yuli 2016.09.10 added
          endif
      enddo
          
          do k=1,ntt
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
              
C--       determine the flux field
      ! K(h)*del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adji(n,k)
          adjQ(n)=0
      enddo
      CALL INFLUX(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,adjQ,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adji(n,k)
          DelAdj(n)=0
      enddo
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,DelAdj,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(h+z)
    !  CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,
    ! & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P,
    ! & Pvec,DelH,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
    ! & unconfined)
      
C--       calculate the sensitivity
      do n=1,nnode
          ! No need to store no head bc node
          ! How about initial condition uncertainty?
          if(kode(n)==1) then
      ! Kode = 1: prescribed head boundary.
              avghead=P(n)
              alpha=avga(n)
              beta=avgb(n)
              idmm=avgidm(n)
              adj(1)=adjQ(n)+
     & avgk(n)*dkrdh2(alpha,beta,idmm,avghead)*DelAdj(n)*DelH(n)
              if(k/=ntt) then
                  Joh(n,ne)=Joh(n,ne)+dt*-adj(1)
              else
                Joh(n,ne)=Joh(n,ne)+
     &             (inversetime(1)-otime(kk)-dt*(ntt-1))*-adj(1)
              endif
          endif
      enddo
          enddo   ! End of do k=1,ntt
      else
C--       determine the gradient field
      ! del(h+z)
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P,
     & Pvec,DelH,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
          do gg=1,ntt!maxval(notime(:))
C--       determine the flux field
      ! K(h)*del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adji(n,gg)
          adjQ(n)=0
      enddo
      CALL INFLUX(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,Locate,
     & Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,adjQ,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       determine the gradient field
      ! del(adj)
      Kfltyp_tmp=0
      do n=1,nnode
          P_tmp(n)=adji(n,gg)
          DelAdj(n)=0
      enddo
      CALL INFLUX2(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp_tmp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P_tmp,
     & Pvec,DelAdj,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
      
C--       calculate the sensitivity
      do n=1,nnode
          ! No need to store no head bc node
          ! How about initial condition uncertainty?
          if(kode(n)==1) then
      ! Kode = 1: prescribed head boundary.
* This is the initial condition alteradjoint term
               adj(1)=0.
               tmp_Joh((gg-1)*nnode+n,ne)=-adj(1)
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
              avghead=P(n)
              alpha=avga(n)
              beta=avgb(n)
              idmm=avgidm(n)
              adj(1)=adjQ(n)+
     & avgk(n)*dkrdh2(alpha,beta,idmm,avghead)*DelAdj(n)*DelH(n)
              tmp_Joh((gg-1)*nnode+n,ne)=
     &                tmp_Joh((gg-1)*nnode+n,ne)+
     &                (inversetime(gg)-inversetime(gg+1))*-adj(1)
          endif
      enddo
          
          enddo   ! End of do gg=1,ntt
      endif
          
          
      return
      endsubroutine SensiJohTransient
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJphTransient(nnode,nts,nts_inv,maxnhwdata,
     & dt,tmax,ntt,kk,adj_f,adji,ne,la,inversetime,otime,
     & ntpump,Jph,tmp_Jph)
      IMPLICIT NONE
      
      integer maxnd
      parameter(maxnd=20000)
      
      integer j,k,n,kk,nn,gg
      integer nnode,la,ne
      integer nts,nts_inv,maxnhwdata
      real*8 dt,tmax
      real*8 adj(8),adj_f(nnode,nts_inv)
      real*8 adji(nnode,nts_inv)
      real*8 inversetime(nts_inv)
      real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      integer ntt
      
      integer ntpump
      real*8 Jph(nnode*ntpump,maxnhwdata)
      real*8 tmp_Jph(nnode*(10000+ntpump),maxnhwdata)
      
      
      if(ntpump==1) then
          do n=1,nnode
* This is the initial condition alteradjoint term
* This is the i.c. t=0 term of the time integral
               do j=1,la
                    if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
                    !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
                        nn=j
                        exit
                    endif
               enddo
               adj(1)=adj_f(n,nn)
               Jph(n,ne)=adj(1)
               Jph(n,ne)=0 ! yuli 2016.09.10 added
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
               do k=1,ntt
                  adj(1)=adji(n,k)
				if(k/=ntt) then
                    Jph(n,ne)=Jph(n,ne)+dt*adj(1)
				else
                    Jph(n,ne)=Jph(n,ne)+
     &                 (inversetime(1)-otime(kk)-dt*(ntt-1))*adj(1)
				endif
               enddo    ! End of do k=1,ntt
          enddo   ! End of do n=1,nelem 
      else
          do gg=1,ntt!maxval(notime(:))
            do n=1,nnode
* This is the initial condition alteradjoint term
               adj(1)=0.
               tmp_Jph((gg-1)*nnode+n,ne)=adj(1)
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
              adj(1)=adji(n,gg)
              tmp_Jph((gg-1)*nnode+n,ne)=
     &                tmp_Jph((gg-1)*nnode+n,ne)+
     &                (inversetime(gg)-inversetime(gg+1))*adj(1)
            enddo   ! End of do n=1,nelem
          enddo   ! End of do gg=1,ntt
      endif
          
          
      return
      endsubroutine SensiJphTransient
!********************************************************************************!
!********************************************************************************!
      FUNCTION NGCD(NA,NB)
      !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
      ! Find greatest common divisor. Yu-Li 2016.06.08 !
      ! Written by Wikipedia user Rwwww                !
      !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        real*8 NA,NB,ngcd
        
        real*8 IA,IB,ITEMP
        
        real*8 zeroa,zerob
        real*8 min
        
        
        if(NA>=NB) then
            min=NB
        else
            min=NA
        endif
        zeroa =  min*0.01
        zerob = min*-0.01
        
        IA = NA
        IB = NB
    !1   IF (IB.NE.0) THEN
    1   IF (IB>zeroa .or. IB<zerob) THEN    
          ITEMP = IA
          IA = IB
          IB = MOD(ITEMP, IB)
          GOTO 1
        END IF
        NGCD = IA
        RETURN
      ENDFUNCTION NGCD
!********************************************************************************!
!********************************************************************************!
	subroutine sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,Flux123)
	implicit none
      
	integer nelem,nnode,Kfltyp,nts_inv,maxnhwdata
	real*8 adj_f(nnode,nts_inv),pms(nnode,nts_inv),x(nnode),y(nnode),
     & hdata(maxnhwdata,2)
	integer Nodmat(Nelem,9),i,nus
	real*8 Jfh(nelem,maxnhwdata)
      
      integer flux123,LocHdata
      real*8 Q1(nnode),Q2(nnode)
      
      
      nus=4
      call SensiJfhSteady(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
      
      LocHdata=nint(hdata(i,1))
      call dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,Kfltyp,
     & maxnhwdata,i,Q1,Q2,Jfh,Flux123)
      
      
	return
	endsubroutine sensiJfqSteady
c----------------------------------------------------------------------
c	this function calculate the control volume of a node..........added by Yuanyuan Zha.
	real*8 function voltot(LocHdata,nelem,nodmat,x,y,nnode)
	implicit none
      
	integer LocHdata,nelem,nnode
	real*8 x(nnode),y(nnode)
	integer Nodmat(Nelem,9)
c	local variables
	integer i,j,nus
	real*8 w1,w2
      
      
	voltot=0.
	do i=1,nelem
          nus=4
          if (Nodmat(nelem,3)==Nodmat(nelem,4) .OR. 
     &       NODMAT(nelem,4).EQ.0) NUS=3
		do j=1,nus
		 if(LocHdata==nodmat(i,j))then
			w1=x(nodmat(i,2))-x(nodmat(i,1))
              w2=y(nodmat(i,4))-y(nodmat(i,1))
			voltot=voltot+w1*w2/real(nus)
		 endif
		enddo
	!need add the other triangular type.....	
      enddo
      
      
	return
	endfunction voltot
!********************************************************************************!
!********************************************************************************!
      subroutine SensiJfqTransient(adj_f,nelem,nodmat,
     &			nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,Flux123,dt_adj)
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata,
     & nus,Nodmat(Nelem,9),kfltyp
	real*8 x(NNODE),y(NNODE),dt

      real*8 Jfh(nelem,maxnhwdata)
      real*8 Jfw(nelem,maxnhwdata)
      integer lochdata,ntt,kk,la,ne
	real*8 adj_f(nnode,nts_inv),inversetime(nts_inv),
     & ppp(nnode,nts),adji(nnode,nts_inv),pmsic(nnode)

	real*8 otime(1499)   !yu-li changes from 100 to current number. Should be larger than "numtim".
      
      integer Flux123
      real*8 Q1(nnode),Q2(nnode)
      
      real*8 dt_adj(nts_inv)
      
      ! Indirect term
      nus=4
      call SensiJfhTransient2(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
    
      ! Direct term
      call dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,Kfltyp,
     & maxnhwdata,ne,Q1,Q2,Jfh,Flux123)
      
      
      return
      endsubroutine SensiJfqTransient
!********************************************************************************!
!********************************************************************************!
      ! Solve 1: d(qx)/dln(K)
      !       2: d(qy)/dln(K)
      !       4: d|q|/dln(K)
      subroutine dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,
     & Kfltyp,maxnhwdata,i,Q1,Q2,Jfq,Flux123)
      implicit none
      
	!dummy variables
	integer nelem,nnode,Kfltyp,maxnhwdata,i
	real*8 x(nnode),y(nnode),Q1(nnode),Q2(nnode)
	integer Nodmat(Nelem,9)
	real*8 Jfq(nelem,maxnhwdata)
      
      integer flux123,LocHdata
      
	!local variables
	integer j,n,m,nus,ifelem
	integer ng(8)
      real*8 qg(8),q1g(8),q2g(8)
	real*8 w1,w2
	real*8 vtot,voltot,dv
      real*8 forward
      
      
      ! d(obs)/dln(K)=q
      do n=1,nelem
          nus=4
          IF(Nodmat(nelem,3)==Nodmat(nelem,4) .or. 
     &       Nodmat(nelem,4)==0) nus=3
          
          do j=1,nus
          	ng(j)=nodmat(n,j)
          enddo
           
          if(nus==4) then
              ! If the element has flux observation
              ! delta(x-xi,t-ti)
              ifelem=0
              do j=1,nus
              	if(ng(j)==LocHdata) Ifelem=1
              enddo
              
            if(ifelem==1)then
              w1=x(nodmat(n,2))-x(nodmat(n,1))
              w2=y(nodmat(n,4))-y(nodmat(n,1))
              
	        ! Add the direct derivative term... added by yuanyuan zha...
              vtot=voltot(LocHdata,nelem,nodmat,x,y,nnode)
              dv=w1*w2/real(nus)
              
              ! Calculate flux
              do j=1,nus
                  q1g(j)=Q1(nodmat(n,j))
                  q2g(j)=Q2(nodmat(n,j))
                  qg(j)=(q1g(j)**2+q2g(j)**2)**0.5
              enddo
              
              if(flux123==1) ! x
     & forward=(q1g(1)+q1g(2)+q1g(3)+q1g(4))/4*dv/vtot
              if(flux123==2) ! y
     & forward=(q2g(1)+q2g(2)+q2g(3)+q2g(4))/4*dv/vtot
              if(flux123==4) ! scalar
     & forward=(qg(1)+qg(2)+qg(3)+qg(4))/4*dv/vtot
              
              Jfq(n,i)=Jfq(n,i)+forward
            endif !End of if(ifelem==1)then
           
          elseif(nus==3) then
              ! Not yet implement
          endif
      enddo
      
      
      return
      endsubroutine dqrdlnk
!********************************************************************************!
!********************************************************************************!
      real*8 function dwrdlna(m,h)
      use material
      implicit none
      ! Added by yuli 2016.09.15
      
      integer m
      real*8 a,b,h,ts,tr
 
      
      if(h.ge.0.)then
         dwrdlna=0.
         return
      endif
      
      a=alphat(m)
      b=betat(m)
      ts=WCS(M)
      tr=WCR(M)
      
      if(idm(m).eq.0) then ! VGM 
          dwrdlna=a*(ts-tr)*(1-b)/b*(1+abs(a*h)**b)**(1/b-2)
     &            *b*abs(a*h)**(b-1)*(-h)
      elseif(idm(m).eq.1) then ! exp
          dwrdlna=0
      elseif(idm(m).eq.2) then ! Gardner-RUSSO
		dwrdlna=a*(ts-tr)*2/(b+2)*(exp(a*h/2)*(1-a*h/2))**(-b/(b+2))
     &            *(-h/2*exp(a*h/2)*(a*h/2))
      endif
      
      return
      endfunction dwrdlna
!********************************************************************************!
!********************************************************************************!
      real*8 function dwrdlnn(m,h)
      use material
      implicit none
      ! Added by yuli 2016.09.15
      
      integer m
      real*8 a,b,h,ts,tr
      real*8 gg
 
      
      if(h.ge.0.)then
         dwrdlnn=0.
         return
      endif
      
      a=alphat(m)
      b=betat(m)
      ts=WCS(M)
      tr=WCR(M)
      
      if(idm(m).eq.0) then ! VGM 
!          dwrdlnn=b*(ts-tr)*(1+abs(a*h)**b)**(1/b-1)
!     &            *log(1+abs(a*h)**b)*(-1)/b**2
           gg = abs(a*h)**b
           dwrdlnn=b*(ts-tr)*(1+gg)**(1/b-1)
     &*(log(1+gg)*(-1)/b**2+((-1+1/b)*gg*log(abs(a*h)))/(1+gg))
! zaiyong zhang
      elseif(idm(m).eq.1) then ! exp
          dwrdlnn=a*h*exp(a*h)*(ts-tr)
      elseif(idm(m).eq.2) then ! Gardner-RUSSO
		dwrdlnn=b*(ts-tr)*(exp(a*h/2)*(1-a*h/2))**(2/(b+2))
     &            *log(exp(a*h/2)*(1-a*h/2))*(-2/(b+2)**2)
      endif
      
      return
      endfunction dwrdlnn
!********************************************************************************!
!********************************************************************************!
      real*8 function dwrdlnts(m,h)
      use material
      implicit none
      ! Added by yuli 2016.09.15
      
      integer m
      real*8 a,b,h,ts,tr
 
      
      if(h.ge.0.)then
         dwrdlnts=0.
         return
      endif
      
      a=alphat(m)
      b=betat(m)
      ts=WCS(M)
      tr=WCR(M)
      
      if(idm(m).eq.0) then ! VGM 
          dwrdlnts=ts*(1+abs(a*h)**b)**(1/b-1)
      elseif(idm(m).eq.1) then ! exp
          dwrdlnts=ts*exp(a*h)
      elseif(idm(m).eq.2) then ! Gardner-RUSSO
		dwrdlnts=ts*(exp(a*h/2)*(1-a*h/2))**(2/(b+2))
      endif
      
      return
      endfunction dwrdlnts
!********************************************************************************!
!********************************************************************************!
      real*8 function dwrdlntr(m,h)
      use material
      implicit none
      ! Added by yuli 2016.09.15
      
      integer m
      real*8 a,b,h,ts,tr
 
      
      if(h.ge.0.)then
         dwrdlntr=0.
         return
      endif
      
      a=alphat(m)
      b=betat(m)
      ts=WCS(M)
      tr=WCR(M)
      
      if(idm(m).eq.0) then ! VGM 
          dwrdlntr=tr*(1-(1+abs(a*h)**b)**(1/b-1))
      elseif(idm(m).eq.1) then ! exp
          dwrdlntr=tr*(1-exp(a*h))
      elseif(idm(m).eq.2) then ! Gardner-RUSSO
		dwrdlntr=tr*((-exp(a*h/2)*(1-a*h/2))**(2/(b+2))+1)
      endif
      
      return
      endfunction dwrdlntr
!********************************************************************************!
!********************************************************************************!
      real*8 function dkrdh2(a,b,idm,h)
      ! dk(h)/dh
      ! k(h) does not include sat K.
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2017.10.16
      !use material
      implicit none
      ! Added by yuli 2017.10.16
      
      integer idm
      real*8 a,b,h,ts,tr
 
      
      if(h.ge.0.)then
         dkrdh2=0.
         return
      endif
      
      !a=alphat(m)
      !b=betat(m)
      !ts=WCS(M)
      !tr=WCR(M)
      
      if(idm.eq.0) then ! VGM 
          dkrdh2=(2*a*(1 - 1/b)*b*(-(a*h))**(b-1)*
     & (1+(-(a*h))**b)**(-2.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b)))
     & /(1 - 1/(1 + (-(a*h))**b))**(1/b) 
     & + 
     & (-a)*(-0.5 + 1/(2.*b))*b*(-(a*h))**(-1 + b)*
     & (1 + (-(a*h))**b)**(-1.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b))**2
      elseif(idm.eq.1) then ! exp
          dkrdh2=a*exp(a*h)
      elseif(idm.eq.2) then ! Gardner-RUSSO
		dkrdh2=a*exp(a*h)
      endif
      
      return
      endfunction dkrdh2
!********************************************************************************!
!********************************************************************************!
      real*8 function dkrdlna(m,h)
      ! dk(h)/dln(a)
      ! k(h) does not include sat K.
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
	use material
	IMPLICIT NONE
      integer m
      real*8 am,b,h,A
 
      a=alphak(1,m)
      b=betak(1,m)
      if(h.ge.0.)then
         dkrdlna=0.
         return
      endif
      if(idm(m).eq.0)then
          ! VGM Corrected by yu-li 2016.06.16 !!! 3D need to be corrected as well. !!!
   !      dkrdlna=-((-1 + b)*(-(a*h))**b*
   !  -     (-1 + ((1 + (-(a*h))**b)**
   !  -          (-1 + 1/b))**(b/(-1 + b)) + 
   !  -       (1 - ((1 + (-(a*h))**b)**
   !  -             (-1 + 1/b))**(b/(-1 + b)))**(1/b))*
   !  -     (5*((1 + (-(a*h))**b)**
   !  -           (-1 + 1/b))**(0.5 + b/(-1 + b)) + 
   !  -       Sqrt((1 + (-(a*h))**b)**
   !  -          (-1 + 1/b))*
   !  -        (-1 + (1 - 
   !  -             ((1 + (-(a*h))**b)**
   !  -                (-1 + 1/b))**(b/(-1 + b)))**
   !  -           (1/b))))/
   !  -  (2.*(1 + (-(a*h))**b)*
   !  -    (1 - ((1 + (-(a*h))**b)**
   !  -          (-1 + 1/b))**(b/(-1 + b)))**(2/b))
          dkrdlna=a*(2*h*(1 - 1/b)*b*(-(a*h))**(b-1)*
     & (1+(-(a*h))**b)**(-2.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b)))
     & /(1 - 1/(1 + (-(a*h))**b))**(1/b) 
     & - 
     & (-h)*(-0.5 + 1/(2.*b))*b*(-(a*h))**(-1 + b)*
     & (1 + (-(a*h))**b)**(-1.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b))**2
! zaiyong zhang ckecked 
          
      elseif(idm(m).eq.1 .or. idm(m).eq.2) then
		dkrdlna=a*h*exp(a*h)
      else
          write(*,*)'dkrdlna model is not implemented'
      endif
      
      return
      endfunction dkrdlna
!**********************************************************************************
!**********************************************************************************
      real*8 function dkrdlnn(m,sh)
      ! dk(h)/dln(n)
      ! k(h) does not include sat K.
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
	use material
	IMPLICIT NONE
      integer m
      real*8 sh
      real*8 a,b,rv,sv,a1,a2,a3,a4,amp,zv,h,EM

      if(sh.ge.0.)then
         dkrdlnn=0.
         return
      endif
      a=dble(alphak(1,m))
      b=dble(betak(1,m))
      h=dble(sh)
      if(idm(m).eq.0)then
          ! VGM Corrected by yu-li 2016.06.16 !!! 3D need to be corrected as well. !!!
    !     rv=1.+(-a*h)**b
    !     sv=rv**(1./b-1.)
    !     zv=sv**(b/(b-1.))
    !     amp=1.-(1.-zv)**(1.-1./b)
    !     a1=-b*(b-1.)*(-a*h)**b*LOG(-a*h)-rv*LOG(rv)
    !     a2=4.*rv*(1.-zv)**(-1./b)
    !     a3=b*(b-1.)**2.*(-a*h)**b*LOG(-a*h)
    !     a4=rv*((b-1.)*LOG(rv)+b*LOG(sv))
    !   dkrdlnn=1./b*rv**(1./b-2.)*amp*(amp*a1+a2*(-zv*(a3+a4)/(rv*(b-1.))
    ! c       +(zv-1.)*LOG(1.-zv)))/(2.*SQRT(sv))
       rv=(1.+(-a*h)**b)
       sv=(1.-1./rv)**(1.-1./b)
!       dkrdlnn=b*
!     & -2*(1-sv)*sv*rv**(-0.5+0.5/b)*
!     & -(Log(1-1/rv)/b**2+((-a*h)**b*(1-1/b)*Log(-a*h))/
!     & ((1-1/rv)*rv**2))+
!     & -(1-sv)**2*rv**(-0.5+0.5/b)*((-0.5*Log(rv))/b**2+
!     & ((-a*h)**b*(-0.5+0.5/b)*Log(-a*h))/rv)
       
!     zaiyong zhang modified 
       dkrdlnn = b*(-2*(1-sv)*sv*rv**(-0.5+0.5/b)*
     & -(Log(1-1/rv)/b**2+((-a*h)**b*(1-1/b)*Log(-a*h))/
     & ((1-1/rv)*rv**2))+(1-sv)**2*rv**(-0.5+0.5/b)*(0.5*(-1+1/b)*
     &  (-a*h)**b*log(-a*h)/rv-0.5*log(rv)/b**2))
       
      elseif(idm(m).eq.1 .or. idm(m).eq.2)then
		dkrdlnn=0.0
      else
          write(*,*) 'dkrdlnn model is not implemented'
      endif
      
      return
      endfunction dkrdlnn
!**********************************************************************************
!**********************************************************************************
      real*8 function dqdf(m,h,dhdf)
	use material
	IMPLICIT NONE
      integer m
      real*8 a,b,dhdf,h,qs,qr
      
      ! Jfw=C(h)*Jfh
   
      if(h.ge.0.)then
         dqdf=0.
         return
      endif   
      a=alphak(1,m)
      b=betak(1,m)
      qs=wcs(m)
      qr=wcr(m)
      dqdf=-(a*(-1 + 1/b)*b*dhdf*(-(a*h))**(-1 + b)*
     -    (1 + (-(a*h))**b)**(-2 + 1/b)*(-qr + qs))
      return
      end
!**********************************************************************************
!**********************************************************************************
      real*8 function dqda(m,h,dhda,lochdata,n)
	use material
	IMPLICIT NONE
      integer m,lochdata,n
      real*8 a,b,dhda,h,qs,qr,arg,EM
    
      if(h.ge.0.)then
         dqda=0.
         return
      endif
      a=alphak(1,m)
      b=betak(1,m)
      qs=wcs(m)
      qr=wcr(m)
      em=1.-1./b
      if(lochdata.eq.n)then
         arg=-h*a
      else
         arg=0.
      endif   
      dqda=(qs-qr)*(-em)*(1+(-a*h)**b)**(-em-1.)*b*(-a*h)**(b-1.)*
     +     (arg-a*dhda)
c      print*,a,b,qs,qr,h,dhda,dqda
      return
      end
!**********************************************************************************
!**********************************************************************************
      real*8 function dqdn(m,h,dhdn,lochdata,n)
	use material
	IMPLICIT NONE
      integer m,n,lochdata
      real*8 a,b,dhdb,h,qs,qr,dhdn,R,S
	REAL*8 TMP1,TMP2,TMP3,TMP4
      a=alphak(1,m)
      b=betak(1,m)
      qs=wcs(m)
      qr=wcr(m)
      if(h.ge.0.)then
         dqdn=0.
         return
      endif 

      R=1.+(-a*h)**b
      S=R**(1./b-1.)
      if(n.ne.lochdata)then
       dqdn=(qs-qr)*((1./b-1.)*R**(1./b-2.)*(-a*b*(-a*h)**(b-1.)*dhdn))
      else
       tmp1=-1./b*S*log(R)
       tmp2=(1./b-1.)*R**(1./b-2.)
       tmp3=b*(-a*h)**b*log(-a*h)
       tmp4=a*b*(-a*h)**(b-1.)*dhdn
       dqdn=(qs-qr)*(tmp1+tmp2*(tmp3-tmp4))
      endif 

      return
      end
!**********************************************************************************
!**********************************************************************************
      ! Derivative for unsaturated parameters in transient case
      ! dC(h)/dln(alpha)
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
      real*8 function dCrdlna(m,h)
	use material
	implicit none
      integer m
      real*8 b,h,a,ff,gg
	real*8 ts,tr

      if(h.ge.0.)then
         dCrdlna=0.
         return
      endif
      a=alphat(m)
      b=betat(m)
	ts=WCS(m)
	tr=WCR(m)
	
      if(idm(m).eq.0) then ! VGM
         dCrdlna=(-(a*h))**(-1 + b)*(1 + (-(a*h))**b)
     &   **(-2 + 1/b)*(-1 + b) - a*h*(-(a*h))**(-2 + b)
     &   *(1 + (-(a*h))**b)**(-2 + 1/b)*(-1 + b)**2 - 
     &   a*h*(-(a*h))**(-2 + 2*b)*(1 + (-(a*h))**b)**(-3 + 1/b)
     &   *(-2 + 1/b)*(-1 + b)*b
	   dCrdlna=dCrdlna*a*(ts-tr)
         ! The following VGM code is identical with the above one.
   !     ff=(1+abs(a*h)**b)**(1/b-2)
   !     gg=abs(a*h)**(b-1)
   !	   dCrdlna=a*(ts-tr)*(b-1)*
   !  &          (gg*ff+
   !  &           a*h*(1-b)*abs(a*h)**(b-2)*ff+
   !  &           a*gg*(1+abs(a*h)**b)**(1/b-3)*(1/b-2)*b*-h*
   !  &           abs(a*h)**(b-1))
      elseif(idm(m).eq.1) then ! exp
		dCrdlna=0.0 ! alphak
          !dCrdlna=b*(ts-tr)*exp(b*h)*(1.0+h*b) ! alphat
      elseif(idm(m).eq.2) then ! Gardner-Russo
          ff=exp(a*h/2)*(1-a*h/2)
		dCrdlna=a*(ts-tr)*h/(b+2)*
     &           (2*a*ff**(2/(b+2))/(a*h-2)+
     &            2*a**2/(a*h-2)/(b+2)*ff**(-b/(b+2))*ff*(h/2+1)+
     &            a**2*ff**(2/(b+2))*-h/(a*h-2)**2)
	else
	    write(*,*)'dCrdlna model is not implemented'
      endif
      
      return
      endfunction dCrdlna
!**********************************************************************************
!**********************************************************************************
      real*8 function dCrdlnn(m,h)
      ! dC(h)/dln(n) for VGM, dC(h)/dln(alphat) for exponential
	use material
	implicit none
      integer m
      real*8 b,h,a,n,ff,gg
	real*8 ts,tr

      if(h.ge.0.)then
         dCrdlnn=0.
         return
      endif
      a=alphat(m)
      b=betat(m)
	ts=WCS(m)
	tr=WCR(m)

      if(idm(m).eq.0)then ! VGM needs to be check. yuli 2016.09
	  n=b
!        dCrdlnn=n*(ts-tr)*(a*(-(a*h))**(-1 + n)*(1 + (-(a*h))**n)
!     &	  **(-2 + 1/n) + a*(-(a*h))**(-1 + n)*(1 + (-(a*h))**n)
!     &      **(-2 + 1/n)*(-1 + n)*Log(-(a*h)) + a*(-(a*h))**(-1 + n)
!     &      *(1 + (-(a*h))**n)**(-2 + 1/n)*(-1 + n)*(((-(a*h))**n
!     &      *(-2 + 1/n)*Log(-(a*h)))/(1 + (-(a*h))**n) 
!     &      - Log(1 + (-(a*h))**n)/n**2))
        
        ! Mathematica
!        ff=(1+abs(a*h)**b)**(1/b-2)
!        gg=abs(a*h)**(b-1)
!        dCrdlnn=b*-a*(ts-tr)*
!     &         (-gg*ff+
!     &          (1+b)*gg*ff*log(abs(a*h))+
!     &          (1-b)*gg*(abs(a*h)**b+1)**(1/b-3)*(-b*(2*h-1)*
!     &   abs(a*h)**b*log(abs(a*h))-(abs(a*h)**b+1)*
!     &   log(abs(a*h)**b+1))/b**2)
        
        ! Hand
!        ff=(1+abs(a*h)**b)**(1/b-2)
!        gg=abs(a*h)**(b-1)
!        dCrdlnn=b*-a*(ts-tr)*
!     &         (-gg*ff+
!     &          (1+b)*gg*ff*log(abs(a*h))+
!     &          (1-b)*gg*ff*(-1/b**2*log(1+abs(a*h)**b)+
!     &   (1/b-2)/(1+abs(a*h)**b)*abs(a*h)**b*log(abs(a*h))))
 !    zaiyong zhang modified       
         ff = (-a*h)**b
         gg = (1+ff)**(-3+1/b)
         dCrdlnn=ff*gg*((-1+b)*b*(-ff+b*(-1+ff))*log(-a*h)-
     &  (1+ff)*(b**2-(-1+b)*log(1+ff)))/(h*b**2)
        
        dCrdlnn=b*dCrdlnn*(ts-tr)
      elseif(idm(m).eq.1) then ! exp
		dCrdlnn=a*(ts-tr)*exp(a*h)*(1.0+a*h) ! alphat
      elseif(idm(m).eq.2) then ! Gardner-Russo
          ff=exp(a*h/2)*(1-a*h/2)
		dCrdlnn=b*a**2*h*(ts-tr)/(a*h-2)*
     &           (ff**(2/(b+2))*-1/(b+2)**2+
     &            ff**(2/(b+2))/(b+2)*log(ff)*-2/(b+2)**2)
	else
	    write(*,*)'dCrdlnn model is not implemented'
      endif
      
      return
      endfunction dCrdlnn
!**********************************************************************************
!**********************************************************************************
      real*8 function dCrdlnts(m,h)
      ! dC(h)/dln(ts)
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
	use material
	implicit none
      integer m
      real*8 am,b,h,a,n
	real*8 ts,tr

      if(h.ge.0.)then
         dCrdlnts=0.
         return
      endif
      a=alphat(m)
      b=betat(m)
	ts=WCS(m)
	tr=WCR(m)

      if(idm(m).eq.0)then ! VGM
	   n=b
         dCrdlnts=ts*a*(-(a*h))**(-1 + n)*
     *	  (1 + (-(a*h))**n)**(-2 + 1/n)*(-1 + n)
      elseif(idm(m).eq.1) then ! exp
		dCrdlnts=ts*a*exp(a*h)
      elseif(idm(m).eq.2) then ! Gardner-Russo
		dCrdlnts=ts*a**2*h*(exp(a*h/2)*(1-a*h/2))**(2/(b+2))/(b+2)/(a*h-2)
	else
	    write(*,*)'dCrdlnts model is not implemented'
      endif
      
      return
      endfunction dCrdlnts
!**********************************************************************************
!**********************************************************************************
      real*8 function dCrdlntr(m,h)
      ! dC(h)/dln(tr)
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
	use material
	implicit none
      
      integer m
      real*8 b,h,a,n
	real*8 ts,tr

      if(h.ge.0.)then
         dCrdlntr=0.
         return
      endif
      a=alphat(m)
      b=betat(m)
	ts=WCS(m)
	tr=WCR(m)

      if(idm(m).eq.0)then ! VGM
	  n=b
        dCrdlntr=-tr*a*(-(a*h))**(-1 + n)*
     *	  (1 + (-(a*h))**n)**(-2 + 1/n)*(-1 + n)

      elseif(idm(m).eq.1) then ! exp
		dCrdlntr=-tr*a*exp(a*h)
      elseif(idm(m).eq.2) then ! Gardner-Russo
		dCrdlntr=-tr*a**2*h*(exp(a*h/2)*(1-a*h/2))**(2/(b+2))/(b+2)/(a*h-2)
	else
	    write(*,*)'dCrdlntr model is not implemented'
      endif
      
      return
      endfunction dCrdlntr
!**********************************************************************************
!**********************************************************************************
!*****!	calculate sensitivity array of Jtsh (h: Pressure head; ts: saturated water content)
	Subroutine SensiJtshTransient2(i,nelem,nnode,nt,nts,nts_inv,nus,
     *                	maxnhwdata,dt,nodmat,x,y,ppp,
     *                    pmsic,adji,Jsh,dt_adj)
      ! This subroutine deals with the horizontal unconfined aquifer.
	use material
	implicit none
	integer i,nelem,nnode,nts,nts_inv,maxnhwdata,nus
	integer Nodmat(Nelem,9),nt
	real*8 ppp(nnode,nts),pmsic(nnode),dt,dt_adj(nt)
	real*8 pg(8),adj(8),adji(nnode,nts_inv)
	real*8 Jsh(nelem,maxnhwdata)
	real*8 x(nnode),y(nnode)
	real*8 sun,w1,w2,term,avghead
	integer n,k,j,lnode
	
	do n=1,nelem
!            dh
!         ts*--*adj integrates in space and time
!            dt
          Jsh(n,i)=0.0
          do k=1,nt
              avghead=0.
              do j=1,nus
                  Lnode =nodmat(n,j)  !node number
                  if (k==1) then
                      !pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt
                      pg(j)= (ppp(lnode,k)-pmsic(lnode))/dt_adj(k)
                  else
                  	!pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt !pg(j) = dh/dt
                  	pg(j)=(ppp(Lnode,k)-ppp(Lnode,k-1))/dt_adj(k) !pg(j) = dh/dt
                  endif
                  avghead=avghead+ppp(lnode,k)
                  adj(j) = adji(Lnode,k)
              enddo ! j
              avghead=avghead/real(nus)
              
              term=wcs(n)
              if(avghead<0) term=0.0
              
              w1=x(nodmat(n,2))-x(nodmat(n,1))
              w2=y(nodmat(n,3))-y(nodmat(n,1))
              
              !Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt
              Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt_adj(k)
          enddo !k
      enddo !n
      
	return
	endSubroutine SensiJtshTransient2
***************************************************************************
***************************************************************************
      subroutine SumJfh(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,9)
      real*8 Jfh(nelem,maxnhwdata),Jfh_zone(nmat,maxnhwdata)
      
      integer i,j,MatGridNum
      
      
      do i=1,nhwdata
          do j=1,nmat 
              Jfh_zone(j,i+ndb-1)=0.
          enddo
      enddo
          
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = nodmat(j,5)
              Jfh_zone(MatGridNum,i+ndb-1) =  
     c        Jfh_zone(MatGridNum,i+ndb-1) + Jfh(j,i)
          enddo
      enddo
      
      return
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      endsubroutine SumJfh
      subroutine SumJfh_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,9)
      real*8 Jfh(nelem,maxnhwdata),Jfh_zone(nmat,maxnhwdata)
      
      integer i,j,MatGridNum
      
      
      do i=1,nhwdata
          do j=1,nmat 
              Jfh_zone(j,i+ndb-1)=0.
          enddo
      enddo
          
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = nodmat(j,9)
              Jfh_zone(MatGridNum,i+ndb-1) =  
     c        Jfh_zone(MatGridNum,i+ndb-1) + Jfh(j,i)
          enddo
      enddo
      
      return
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      endsubroutine SumJfh_3D
      subroutine SumJfhzone(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,NodMatMat,Jfh_zone)
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,9),
     & NodMatMat(nmat,9)
      real*8 Jfh_zone(nmat,maxnhwdata)
      
      integer nzone
      real*8,allocatable:: Jfh(:,:)
      
      integer i,j,MatGridNum
      
      if(allocated(Jfh)) deallocate(Jfh)
      nzone=maxval(NodMatMat(:,5))
      allocate(Jfh(nzone,nhwdata))
      do i=1,nhwdata
          do j=1,nzone 
              Jfh(j,i)=0.
          enddo
      enddo
      
      ! Sum sensi in the same material up
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = NodMatMat(j,5)
              Jfh(MatGridNum,i) =  
     c        Jfh(MatGridNum,i) + Jfh_zone(j,i+ndb-1)
          enddo
      enddo
      
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = NodMatMat(j,5)
              Jfh_zone(j,i+ndb-1)=Jfh(MatGridNum,i)
          enddo
      enddo
      
      return
      endsubroutine
      subroutine SumJfhzone_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,NodMatMat,Jfh_zone)
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,9),
     & NodMatMat(nmat,9)
      real*8 Jfh_zone(nmat,maxnhwdata)
      
      integer nzone
      real*8,allocatable:: Jfh(:,:)
      
      integer i,j,MatGridNum
      
      if(allocated(Jfh)) deallocate(Jfh)
      nzone=maxval(NodMatMat(:,9))
      allocate(Jfh(nzone,nhwdata))
      do i=1,nhwdata
          do j=1,nzone 
              Jfh(j,i)=0.
          enddo
      enddo
      
      ! Sum sensi in the same material up
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = NodMatMat(j,9)
              Jfh(MatGridNum,i) =  
     c        Jfh(MatGridNum,i) + Jfh_zone(j,i+ndb-1)
          enddo
      enddo
      
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = NodMatMat(j,9)
              Jfh_zone(j,i+ndb-1)=Jfh(MatGridNum,i)
          enddo
      enddo
      
      return
      endsubroutine
!********************************************************************************!
!********************************************************************************!
      subroutine linearpert2(nelem,nnode,maxnhwdata,var,vara,varn,
     & lhdata,hdata,porw,Jfh,Jfw,Jah,Jaw,Jnh,Jnw)
      use material
      implicit none
      
      integer nelem,maxnhwdata,nnode,lhdata(maxnhwdata)
      real*8 var,vara,varn,hdata(maxnhwdata,2)
      real*8 Jfh(nelem,maxnhwdata),Jfw(nelem,maxnhwdata),
     & Jah(nelem,maxnhwdata),Jaw(nelem,maxnhwdata),
     & Jnh(nelem,maxnhwdata),Jnw(nelem,maxnhwdata)
      character*2 porw(maxnhwdata)
      
      ! Linear pert.
      integer in,i,j,k,m,n
      real*8 tmp,sum,temp
	real*8 hat(maxnhwdata),wat(maxnhwdata)
      real*8 TE(NELEM),TN(NNODE)
      character*10 filen
      
* Calculate linearized perturbation
*        use array TE(NELEM) which is averaged moisture content
*        in elements as temporary storage for parameter perturbations
         
   !         write(*,*) 'file name containing heterogeneous parameters'
   !         read(*,*) filen
            open(unit=70,file=filen)
            tmp=log(satk(1,1))                   !Take the satk(1,1) as the initial mean 
            do in=1,nelem
               read(70,*) te(in)
               te(in)=log(te(in))-tmp            !calculate the perturbation
            enddo   
            do i=1,maxnhwdata
               hat(i)=0.
               wat(i)=0.
            enddo   
* if K is heterogeneous
            if(var.gt.0.)then
               do i=1,maxnhwdata
                  if(porw(i).eq.'p')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jfh(n,i)*te(n)             ! (n*1)traspose* (n*1) = 1
                     enddo
                     hat(i)=hat(i)+sum                     !Calculate the perburtation of each head at a observation well casused by K
                  elseif(porw(i).eq.'w')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jfw(n,i)*te(n)
                     enddo
                     wat(i)=wat(i)+sum
                  else
                     call printmessage('error in porw')
                     return
                  endif   
               enddo
            endif
            tmp=log(alphat(1))
            temp=log(betat(1))
            do in=1,nelem
               read(70,*) te(in),tn(in)
            enddo
            do in=1,nelem
               read(70,*) te(in),tn(in)
               te(in)=log(te(in))-tmp
               tn(in)=log(tn(in))-temp
            enddo
            close(70)
* if alpha is heterogeneous
            if(vara.gt.0.)then
               do i=1,maxnhwdata
                  if(porw(i).eq.'p')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jah(n,i)*te(n)
                     enddo
                     hat(i)=hat(i)+sum
                  elseif(porw(i).eq.'w')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jaw(n,i)*te(n)
                     enddo
                     wat(i)=wat(i)+sum
                  else
                     call printmessage('error in porw')
                     return
                  endif   
               enddo
            endif
* if n is heterogeneous
            if(varn.gt.0.)then
               do i=1,maxnhwdata
                  if(porw(i).eq.'p')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jnh(n,i)*tn(n)
                     enddo
                     hat(i)=hat(i)+sum
                  elseif(porw(i).eq.'w')then
                     sum=0.
                     do n=1,nelem
                        sum=sum+Jnw(n,i)*tn(n)
                     enddo
                     wat(i)=wat(i)+sum
                  else
                      call printmessage('error in porw')
                     return
                  endif   
               enddo
            endif
* write linearized perturbations to output file
            open(unit=71,file='linpert.out')
            write(71,*) maxnhwdata
            do i=1,maxnhwdata
               if(porw(i).eq.'p')then
            write(71,*) lhdata(i),hdata(i,1),hat(i),porw(i)
               elseif(porw(i).eq.'w')then
            write(71,*) lhdata(i),hdata(i,1),wat(i),porw(i)
               else
                   call printmessage('error in porw')
                  return
               endif
            enddo  
            close(71)
           
      call printmessage('Linearized 
     *perturbations of pressure and moisture in linpert.out')
      
      return
      endsubroutine linearpert2
***************************************************************************
***************************************************************************
      subroutine FullySatAdjoint1(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     * bchflag,Joh,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,epsv,Angnrm,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nObvWellAdj,ObvWellAdj,ObvWellAdjTime,ObvWellAdjTimeAll,
     & adj_f_AllObvwell,la_AllObvwell,inversetime_AllObvwell,nts_inv,
     & Q1ms,Q2ms,ObvWellAdjporw,tnms,maxnhwdaet,outtim,SatAdjDoneFlag,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,mband,nelem,nts,nhwdata,
     & kprob,kstdy,iout,its,kfltyp,kode,lump,nconct,ntotal,
     & nvar,ndiag,locate,ndb,nodmat,linearpert,ids,mxprnt
	real*8 dt,p,pms,p1,cang,q,sang(Nelem),x,y,epsf,avghead,
     & te,tmax,tn,timkod
      
      integer i,j,k,m,n
      integer nus,niter
      
      parameter(maxnd=20000)
      CHARACTER*10 STORE(2)
	character*128 string
      character*2 porw(maxnhwdata)
      REAL*8 A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,XVEC
      DIMENSION A(NNODE,MBAND),B(NNODE),
     * Cang(NELEM),
     * DECOMP(NNODE,MBAND),KODE(NNODE),
     * LOCATE(NNODE),NCONCT(NNODE,MBAND),NDIAG(NNODE),
     * Nodmat(Nelem,9),NTOTAL(NNODE),
     * P(NNODE),PVEC(NNODE),P1(NNODE),Q(NNODE),QVEC(NNODE),
     * RVEC(NNODE),SVEC(NNODE),TE(NELEM),TN(NNODE),
     * X(NNODE),XVEC(NNODE),Y(NNODE),pms(nnode,nts_inv)

      real*8 pg(8),adj(8),elapsed,timef
      real*8 adj_f(nnode,nts_inv),adj_0(nnode)
      
      real*8 Jfh(nelem,maxnhwdaet)
	real*8 Jsh(nelem,maxnhwdaet)
      real*8 Jah(nelem,maxnhwdaet)
      real*8 Jnh(nelem,maxnhwdaet)
      real*8 Jtsh(nelem,maxnhwdaet)
      real*8 Jtrh(nelem,maxnhwdaet)
      
      real*8 hdata(maxnhwdata,2)
      real*8 pmsic(nnode)
      integer lochdata,lhdata(maxnhwdata),TIME

!	storage variables
	integer ntt,la,nfor
      
      logical found
      integer kk,ne,nn,nt
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499)   !yu-li changes from 100 to current number. Should be larger than "numtim". 
	real*8 otime(1499)                             !yu-li changes from 100 to current number. Should be larger than "numtim". 
	character*2 notype(maxnhwdaet)
      
      real*8 timehdata(maxnhwdata)
	real*8 dtmul,dtmax,toltime,ddt,tdt
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),
     * inversetime(nts_inv),fortime(nts)
      
      integer nmat,MatGridNum  !Rubin
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Jfh_zone(nmat,maxnhwdata)
      real*8 Jsh_zone(nmat,maxnhwdata)
      real*8 Jah_zone(nmat,maxnhwdata)
      real*8 Jnh_zone(nmat,maxnhwdata)
      real*8 Jtsh_zone(nmat,maxnhwdata)
      real*8 Jtrh_zone(nmat,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph(nnode*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      integer mm,mmm
      
      integer gg
      real*8 tmp_Jph(nnode*(10000+ntpump),1)
      real*8 adjoint_time_step(nts+100,nobwell)
      real*8 tmp_timehdata(maxnd)
      integer tmp_notime(maxnd)
      real*8 tmp_otime(maxnd)
      
      ! Find out greatest common divisor
      real*8 NA,NB,ngcd
      
      integer section,atsc
      integer tmp_rows,tmp_rowe,rows,rowe
      real*8 tmp_pumpt(ntpump+1)
      integer adjoint_time_step_category(nts+100,nobwell)
      
      integer ne2
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer kct,NNodeMat,NodMatMat(nmat,9)
      
      ! Adjoint state variable. yu-li 2016.07.26 start
      ! Since adj is independent with head in fully saturated flow
      ! (thus is uncorrelated with pumping rate and location),
      ! if stress 2 includes the same obwell as in stress 1,
      ! we could directly use the adj calculated in stress 1  
      ! and save some computation time. yu-li 2016.07.26
      integer nts_inv
      integer nObvWellAdj,ObvWellAdj(nObvWellAdj)
      integer la_AllObvwell(nObvWellAdj)
      real*8 ObvWellAdjTime(nObvWellAdj)
      real*8 ObvWellAdjTimeAll(maxnhwdata,nObvWellAdj)
      real*8 inversetime_AllObvwell(nts_inv+2,nObvWellAdj)
      real*8 adj_f_AllObvwell(nnode,(nts_inv+2),nObvWellAdj)
      character*2 ObvWellAdjporw(nObvWellAdj)
      integer SatAdjDoneFlag
      ! Adjoint state variable. yu-li 2016.07.26 end
      
      ! Flux observed data
      integer maxnhwdaet
      real*8 outtim(maxnhwdaet)
      real*8 Q1(nnode),Q2(nnode)
      real*8 Q1ms(nnode,maxnhwdaet)
      real*8 Q2ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      ! fft
      real*8 Rffr_fft(maxnhwdata,3,nmat),Rffr_spec(maxnhwdata,3),
     & tmp_Jfh(maxnhwdata),period,amp(nmat),phase(nmat),TimeLag(nmat),
     & tmp
      
      real*8 time_start,time_end
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,nnode_BCH,ntBCH,
     & node_to_be_est_BCH(nnode_BCH)
      real*8 BCHt(maxnd),
     & Joh(nnode*ntBCH,maxnhwdata)
      real*8 epsv,Angnrm(Nnode),Bq(Nnode)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 dt_adj(nts_inv)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! River
      integer, allocatable :: river(:,:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nriver,nnriver,max_nriver
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! River
      open(unit=90,file='river.dat')
      read(90,*) nnriver
      max_nriver=0
      do i=1,nnriver
          read(90,*) nriver
          if(nnriver>max_nriver) max_nriver=nriver
          do j=1,nriver
              read(90,*)
          enddo
      enddo
      rewind(90)
      if(allocated(river)) deallocate (river)
      if(allocated(river_ic)) deallocate (river_ic)
      if(allocated(S0)) deallocate (S0)
      if(allocated(C0)) deallocate (C0)
      allocate(river(max_nriver,nnriver),
     & river_ic(max_nriver,nnriver),S0(max_nriver,nnriver),
     & C0(max_nriver,nnriver))
      read(90,*)
      do j=1,nnriver
          read(90,*) nriver
	    ! Read data
          do i=1,nriver
              read(90,*) river(i,j),river_ic(i,j),S0(i,j),C0(i,j)
          enddo
          !!! Sort the river from upstream to downstream !!!
      enddo
      close(90)
      
      
      if(kstdy.eq.1)then
          if(myrank==0) then
          if(niter==0) then
         write(string,*) 'calculating steady state adjoint ',
     &                   'for stress ',kct
         CALL PRINTMESSAGE(trim(adjustl(string)))
         CALL PRINTMESSAGE_5(trim(adjustl(string)))
          endif
          endif
c         elapsed=timef()
c         print*,elapsed, ' milliseconds'
* calculate steady state adjoint sensitivity for all h data locations
      if(fflag/=1 .and. kct/=1) then
        ! No need to calculate Jph again if K and Ss do not change.
      else
         time=1
         !do i=1,nhwdata ! Adjoint state variable. yu-li 2016.07.26
         if(kct==1 .or. SatAdjDoneFlag==0) then ! Adjoint state variable. yu-li 2016.07.26
             SatAdjDoneFlag=1
            do j=1,nnode
               p(j)=pms(j,1)
               p1(j)=0.
               Q1(j)=Q1ms(j,1)
               Q2(j)=Q2ms(j,1)
               tn(j)=tnms(j,1)
            enddo
            
         call para_range(1,nObvWellAdj,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nObvWellAdj ! Adjoint state variable. yu-li 2016.07.26
             if(ObvWellAdjporw(i)=='p' .or. 
     &          ObvWellAdjporw(i)=='q1' .or. 
     &          ObvWellAdjporw(i)=='q2') then
                 continue
             else
                 goto 747
             endif
      
            ! Adjoint state variable. yu-li 2016.07.26 start
            !lochdata=nint(hdata(i-1+ndb,1))  ! nint(5.7)=6.0, nint(5.3)=5.0
            lochdata=ObvWellAdj(i)
            typehdata=ObvWellAdjporw(i)
            ! Adjoint state variable. yu-li 2016.07.26 end
            
C---- Generate terms of matrix equation
      if(ModDims23==2)
     & CALL MATRIX_f(Cang,a,Dt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
      if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,DT,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
      
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2)
     & CALL AdjointSource(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3)
     & CALL AdjointSource3D(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      
C---- Incorporating prescribed head boundary conditions
      !CALL SPECIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      CALL SPECIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
C---- Solve adjoint state variable spatial distribution
    !  CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
      CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
      
      ! Adjoint state variable. yu-li 2016.07.26 start
            !do j=1,nnode
            !   adj_f(j,1)=b(j)
            !enddo
      do j=1,nnode
	     adj_f_AllObvwell(j,1,i)=b(j)
      enddo
      
747   continue
         enddo ! End of do i=1,nObvWellAdj
         
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         call SendInfo_r8_adj_f_AllObvwell(nprocs,adj_f_AllObvwell,
     & nnode,(nts_inv+2),nObvWellAdj,nObvWellAdj)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif ! End of if(kct==1 .or. SatAdjDoneFlag==0)
      ! Adjoint state variable. yu-li 2016.07.26 end

          !  if(iout.ge.3)then
          !     do j=1,nnode
          !        write(39,*) j,adj_f(j,1)
          !     enddo
          !  endif 
          !open(777,file='adj_f.dat')
          !do j=1,nnode
          !write(777,'(F12.8)') adj_f(j,1)
          !enddo
          !close(777)
      
          ! Adjoint state variable. yu-li 2016.07.26 start
            do j=1,nnode
               p(j)=pms(j,1)
               Q1(j)=Q1ms(j,1)
               Q2(j)=Q2ms(j,1)
               tn(j)=tnms(j,1)
            enddo
            
         call para_range(1,nhwdata,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nhwdata
            
            lochdata=nint(hdata(i-1+ndb,1))  ! nint(5.7)=6.0, nint(5.3)=5.0
            typehdata=porw(i-1+ndb)
            do kk=1,nObvwellAdj
                if(lochdata == ObvWellAdj(kk) .and.
     &             typehdata==ObvWellAdjporw(kk)) exit
            enddo
            do j=1,nnode
               adj_f(j,1)=adj_f_AllObvwell(j,1,kk)
            enddo
          ! Adjoint state variable. yu-li 2016.07.26 end
C---- Steady State Jfh, Jah, Jnh sensitivity
!         if (momFlag==1) then !JM1S
!	   call	SensiJM1S(i,nelem,nnode,pms,adj_f,maxnhwdata,
!    + x,y,z,nodmat,nts,nus,JM1S,Moment0)
!	else 
            if(fflag==1) then
              if(porw(i)=='p') then
                if(ModDims23==2)
     & call SensiJfhSteady(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
                if(ModDims23==3)
     & call SensiJfhSteady_3D(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,z,Jfh,pms,adj_f,i,nus,nts_inv)
              elseif(porw(i)=='q1') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,1)
              elseif(porw(i)=='q2') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,2)
              endif
            endif
            ! Estimate pumping yuli 2016.05.17
            if(pflag==1) then
              call SensiJphSteady(nnode,maxnhwdata,adj_f,i,nts_inv,Jph)
            endif
            ! Estimate boundary head yuli 2017.10.16
            if(bchflag==1) then
              call SensiJohSteady(nnode,maxnhwdata,adj_f,i,nts_inv,Joh,
     & Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,Mband,
     & Nconct,Ndiag,Nelem,Nodmat,Ntotal,P,Pvec,Q,Qvec,Q1,Q2,Rvec,
     & Sang,Svec,X,Xvec,Y,unconfined)
            endif
      
         enddo ! End of do i=1,nhwdata
      
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(fflag==1) call SendInfo_r8_pms(nprocs,Jfh,nelem,
     & maxnhwdata,nhwdata)
         if(pflag==1) call SendInfo_r8_pms(nprocs,Jph,nnode*ntpump,
     & maxnhwdata,nhwdata)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif ! End of if(fflag/=1 .and. sflag/=1 .and. aflag/=1 .and. nflag/=1 .and. kct/=1) then
!************************************************************      
* end of the nhwdata pressure head data loop for steady state
*************************************************************
      else
         if(myrank==0) then
           if(niter==0) then
             write(string,*) 
     & 'calculating transient state adjoint for stress ',kct
             CALL PRINTMESSAGE(trim(adjustl(string)))
             CALL PRINTMESSAGE_5(trim(adjustl(string)))
           endif
         endif
         
         if(fflag==1 .or. sflag==1 .or. tsflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
         if(kct==1 .or. SatAdjDoneFlag==0) then ! Adjoint state variable. yu-li 2016.07.26
             SatAdjDoneFlag=1
             
         call para_range(1,nObvWellAdj,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nObvWellAdj ! Adjoint state variable. yu-li 2016.07.26
         !do i=1,nobwell ! Adjoint state variable. yu-li 2016.07.26
            if(niter==0) then
            !call cpu_time(time_start)
            !write(*,*) time_start
		  WRITE (string,'("Calculate sensitivity of node ", I6,3XA2)')
   !  c			  noloc(i) ! Adjoint state variable. yu-li 2016.07.26
     c			  ObvWellAdj(i),ObvWellAdjporw(i) ! Adjoint state variable. yu-li 2016.07.26
            CALL PRINTMESSAGE(trim(adjustl(string)))
            endif
            
            do j=1,nnode
               p1(j)=0.
            enddo
* solve adjoint state backwards in time from data collection time to 
* initial condition time.  
          !toltime=timehdata(nob(i,notime(i))-1+ndb) ! Adjoint state variable. yu-li 2016.07.26
          toltime=ObvWellAdjTime(i) ! Adjoint state variable. yu-li 2016.07.26
            
		inversetime(1)=toltime
	    !do j=1,nelem
	    !    adj_f(j,1)=0.0
	    !enddo
		la=1
		ddt=dt
          
          ! otime: Time steps that must be calculated for adjoint variable. It is reverse timehdata.
          ! toltime: Max obs time in timehdata at single well single stress.
          ! notime: Number of time in timehdata.
          ! timehdata: Time which has observed head.
          ! inversetime: Adjoint variable calculation time steps.
          
          ! Adjoint state variable. yu-li 2016.07.26 start
          !do j=1, notime(i)
          !    otime(j)=toltime-timehdata(nob(i,j)-1+ndb)
          !enddo
          do j=1,maxnhwdata
              if(ObvWellAdjTimeAll(j,i)<0) exit
              otime(j)=toltime-ObvWellAdjTimeAll(j,i)
          enddo
          ! Adjoint state variable. yu-li 2016.07.26 end
          
          do k=1,nfor
          	if(dabs(fortime(k)-inversetime(1))<0.001*dt) exit
          enddo
          do j=1,nnode
              p(j)=pms(j,k)
          enddo
          
          ! No need the following when flow condition is fully sat.
          !do k=1,maxnhwdaet
          !	if(dabs(outtim(k)-inversetime(1))<0.001*dt) exit
          !enddo
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          
          ! Adjoint state variable. yu-li 2016.07.26 start
          !lochdata=noloc(i)
          lochdata=ObvWellAdj(i)
          typehdata=ObvWellAdjporw(i)
          ! Adjoint state variable. yu-li 2016.07.26 end
          nt=1
          do while( toltime>=0)
* time is used as a flag here, time =1 and the adjoint gets pinged
               if(toltime.eq.inversetime(1))then
                  time=1
               else
                  time=-1
               endif
          
               tdt=ddt
               if(dabs(otime(nt)-toltime+ddt)<0.0001*dt) then
                    nt=nt+1
               elseif(  toltime-ddt<otime(nt) )then
                    tdt=toltime-otime(nt)
                    nt =nt+1            
               endif
               if(toltime<tdt) tdt =toltime
               
              ! If toltime=0
              if(tdt==0) then
                do j=1,nnode
                  adj_f(j,la)=adj_f(j,la-1)
                  p1(j)=adj_f(j,la-1)
                enddo 
                exit
              endif
* time is used as a flag here, time =1 and the adjoint gets pinged
               
              ! Solve AX=B for adjoint variable.
          if(ModDims23==2)
     & CALL MATRIX_f(Cang,a,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
          if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,tdt,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
               
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2)
     & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3)
     & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)

		!call SPeCIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
          call SPeCIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Its,
     & P,p1,ppp,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver,river_ic(:,j),S0(:,j),C0(:,j),
     & 1,Q)
      enddo
      
    !   CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
          ! Orthomin
               CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,
     *                       NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
        
               do j=1,nnode
                 adj_f(j,la)=b(j)
                  p1(j)=b(j)
               enddo
               
               if(dabs(toltime)<0.0001*dt) exit
            la=la+1
            toltime=toltime-tdt
            inversetime(la)=toltime   
			ddt=ddt*dtmul
              if(ddt>dtmax) ddt=dtmax
          enddo ! End of do while( toltime>=0)
          
         ! Adjoint state variable. yu-li 2016.07.26 start
          ! Store adj_f
          !k=0
          !do j=1,i-1
          !    k=k+la_AllObvwell(j)
          !enddo
          do j=1,la
              adj_f_AllObvwell(:,j,i)=adj_f(:,j)
          enddo
          
          ! Store la
          la_AllObvwell(i)=la
          
          ! Store inversetime
          do j=1,la
              inversetime_AllObvwell(j,i)=inversetime(j)
          enddo
         enddo ! End of do i=1,nObvWellAdj
      
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         call SendInfo_r8_adj_f_AllObvwell(nprocs,adj_f_AllObvwell,
     & nnode,(nts_inv+2),nObvWellAdj,nObvWellAdj)
         call SendInfo_i4_estf(nprocs,la_AllObvwell,nObvWellAdj)
         call SendInfo_r8_pms(nprocs,inversetime_AllObvwell,nts_inv+2,
     & nObvWellAdj,nObvWellAdj)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         endif ! End of if(kct==1 .or. SatAdjDoneFlag==0) then
         
         call para_range(1,nobwell,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nobwell
             
            lochdata=noloc(i)
            typehdata=notype(i) !porw(nob(i,notime(i))-1+ndb) !!===Need to be check=== yuli
            do kk=1,nObvwellAdj
                if(lochdata == ObvWellAdj(kk) .and.
     &             typehdata==ObvWellAdjporw(kk)) exit
            enddo
            
            ! If have multiple stress,
            ! use the longest obs time as the initial condition for 
            ! the calculation of adjoint state variable to save computation time.
            ! If the dt is fixed, J will remain the same.
            ! If the dt is not fixed,
            ! the J at the final obs time will slightly differ from using the actual
            ! longest obs time. 
            ! (In my test, the max J difference is 0.39% ans min is -0.05%)
            ! Thus, the estimated result will be slightly worse at the same iteration.
            ! yu-li 2016.07.26
            toltime=ObvWellAdjTime(kk)
            !toltime=timehdata(nob(i,notime(i))-1+ndb)
            do j=1, notime(i)
              otime(j)=toltime-timehdata(nob(i,j)-1+ndb)
            enddo
            
            la=la_AllObvwell(kk)
            
            !k=0
            !do j=1,kk-1
            !    k=k+la_AllObvwell(j)
            !enddo
            do j=1,la
               adj_f(:,j)=adj_f_AllObvwell(:,j,kk)
            enddo
            
            do j=1,la
               inversetime(j)=inversetime_AllObvwell(j,kk)
            enddo
            
             ! Adjoint state variable. yu-li 2016.07.26 end
             
* This is the end of the adjoint timestep back to initial condition
* Call matrix_f to set up alteradjoint (second equation for i.c.)
* set up load vector which consists of adj_f(j,0) and storage term	
* Do the integration over elememts for sensitivity hdata to f
* for alteradjoint Jfh term
        do kk=1,notime(i)
         ! Calculate adji
         ! 
         ! Although Jfh is gotten from different time increments, 
         ! the trend of Jfh is similar with the Jfh got from identical time increments.
         ! So it is ok to use different time increments (dt*dtmul)
         ! to calculate Jfh and save some computation time.
!         adji(:,:)=0 ! No need to set to zero.
            
          ! Interpolate adji with same time interval from adj_f.
          !time_h=timehdata(nob(i,kk)-1+ndb)
    !      call sample(otime(kk),fortime,nfor,dt,la,inversetime,nnode,
    ! * nts,nts_inv,ntt,pms,ppp,adj_f,adji)
    !      dt_adj(:)=dt
          
          ! Interpolate adji with varying time interval to speed up the integration
          call sample_FullySat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,pms,ppp,adj_f,adji,
     * dt_adj,dtmul,dtmax)
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          !open(777,file='adj_f.dat')
          !do j=1,nnode
          !write(777,'(<la>(2XF12.8))') (adj_f(j,n),n=1,la)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(777,file='adj_f'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (adj_f(j,n),n=1,ntt)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(unit=777,file='adji'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (adji(j,n),n=1,ntt)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(unit=777,file='ppp'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (ppp(j,n),n=1,ntt)
          !enddo
          !close(777)
          
          ! Adjoint Variable
          ! adj_0 = Spatial integration term. Initial condition term.
          ! adj_f = Spatial and temporal integration term. t=0 term.
          ! adji = Spatial and temporal integration term. t>0 term.
          
!*********calculate Jfh (h: Pressure head; f: K )
          if(fflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p') then
                if(ModDims23==2)
     & call SensiJfhTransient2(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
                if(ModDims23==3)
     & call SensiJfhTransient2_3D(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,z,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q1') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     & nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,1,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q2') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     &			nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,2,dt_adj)
              endif
          endif
          
          ! Calculate Jsh (h: Pressure head; S: storage )
	    if (sflag==1) then
            ! Jsh, Jsq1, Jsq2, Jsq, Jsw have identical formulas.
            if(ModDims23==2)
     & call SensiJsh(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jsh,dt_adj)
            if(ModDims23==3)
     & call SensiJsh_3D(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,z,ppp,pmsic,adji,Jsh,dt_adj)
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
	    if (tsflag==1) then
            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
          endif
          endif
        enddo   ! End of do kk=1,notime(i)
      !call cpu_time(time_end)
      !write(*,*) time_end
      !write(*,*) time_end-time_start
      enddo     ! End of do i=1,nobwell
      
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(ERTflag==1) then
         if(fflag==1) call SendInfo_r8_Jfh2(nprocs,Jfh,nelem,maxnhwdata,
     & nobwell,notime,nob,maxnhwdaet)
         if(sflag==1) call SendInfo_r8_Jfh2(nprocs,Jsh,nelem,maxnhwdata,
     & nobwell,notime,nob,maxnhwdaet)
         if(tsflag==1) call SendInfo_r8_Jfh2(nprocs,Jtsh,nelem,
     & maxnhwdata,nobwell,notime,nob,maxnhwdaet)
         else
          if(fflag==1) call SendInfo_r8_Jfh(nprocs,Jfh,nelem,maxnhwdata,
     & nobwell,notime)
          if(sflag==1) call SendInfo_r8_Jfh(nprocs,Jsh,nelem,maxnhwdata,
     & nobwell,notime)
          if(tsflag==1) call SendInfo_r8_Jfh(nprocs,Jtsh,nelem,
     & maxnhwdata,nobwell,notime)
         endif
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif   ! End of if(fflag==1 .or. sflag==1 .or. tsflag==1) then
      !open(777,file='Jfh.dat')
      !do i=1,nmat
      !    write(777,'(30(2XF13.9))') (Jfh(i,k),k=1,notime(1))
      !enddo
      !close(777)
      
* end of the nhwdata pressure head data loop for transient adjoint 
* state sensitivity
!************************************************************
!************************************************************  
      endif    ! End of if for kstdy
      
      
      endsubroutine FullySatAdjoint1
***************************************************************************
***************************************************************************
      subroutine FullySatAdjoint2(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,mband,nelem,nts,nhwdata,
     & kprob,kstdy,iout,its,kfltyp,kode,lump,nconct,ntotal,
     & nvar,ndiag,locate,ndb,nodmat,linearpert,ids,mxprnt
      integer nts_inv
	real*8 dt,p,pms,p1,cang,q,sang(Nelem),x,y,epsf,avghead,
     & te,tmax,tn,timkod
      
      integer i,j,k,m,n
      integer nus,niter
      
      parameter(maxnd=20000)
      CHARACTER*10 STORE(2)
	character*128 string
      character*2 porw(maxnhwdata)
      REAL*8 A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,XVEC
      DIMENSION A(NNODE,MBAND),B(NNODE),
     * Cang(NELEM),
     * DECOMP(NNODE,MBAND),KODE(NNODE),
     * LOCATE(NNODE),NCONCT(NNODE,MBAND),NDIAG(NNODE),
     * Nodmat(Nelem,9),NTOTAL(NNODE),
     * P(NNODE),PVEC(NNODE),P1(NNODE),Q(NNODE),QVEC(NNODE),
     * RVEC(NNODE),SVEC(NNODE),TE(NELEM),TN(NNODE),
     * X(NNODE),XVEC(NNODE),Y(NNODE),pms(nnode,nts_inv)

      real*8 pg(8),adj(8),elapsed,timef
      real*8 adj_f(nnode,nts_inv),adj_0(nnode)
      
      real*8 Jfh(nelem,maxnhwdaet)
	real*8 Jsh(nelem,maxnhwdaet)
      real*8 Jah(nelem,maxnhwdaet)
      real*8 Jnh(nelem,maxnhwdaet)
      real*8 Jtsh(nelem,maxnhwdaet)
      real*8 Jtrh(nelem,maxnhwdaet)
      
      real*8 hdata(maxnhwdata,2)
      real*8 pmsic(nnode)
      integer lochdata,lhdata(maxnhwdata),TIME

!	storage variables
	integer ntt,la,nfor
      
      logical found
      integer kk,ne,nn,nt
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499)   !yu-li changes from 100 to current number. Should be larger than "numtim". 
	real*8 otime(1499)                             !yu-li changes from 100 to current number. Should be larger than "numtim". 
	character*2 notype(maxnhwdaet)
      
      real*8 timehdata(maxnhwdata)
	real*8 dtmul,dtmax,toltime,ddt,tdt
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),
     * inversetime(nts_inv),fortime(nts)
      
      integer nmat,MatGridNum  !Rubin
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Jfh_zone(nmat,maxnhwdata)
      real*8 Jsh_zone(nmat,maxnhwdata)
      real*8 Jah_zone(nmat,maxnhwdata)
      real*8 Jnh_zone(nmat,maxnhwdata)
      real*8 Jtsh_zone(nmat,maxnhwdata)
      real*8 Jtrh_zone(nmat,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph(nnode*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer kct,NNodeMat,NodMatMat(nmat,9)
      
      ! Flux observed data
      integer maxnhwdaet
      real*8 outtim(maxnhwdaet)
      real*8 Q1(nnode),Q2(nnode)
      real*8 Q1ms(nnode,maxnhwdaet)
      real*8 Q2ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 time_start,time_end
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 dt_adj(nts_inv)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! River
      integer, allocatable :: river(:,:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nriver,nnriver,max_nriver
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! River
      open(unit=90,file='river.dat')
      read(90,*) nnriver
      max_nriver=0
      do i=1,nnriver
          read(90,*) nriver
          if(nnriver>max_nriver) max_nriver=nriver
          do j=1,nriver
              read(90,*)
          enddo
      enddo
      rewind(90)
      if(allocated(river)) deallocate (river)
      if(allocated(river_ic)) deallocate (river_ic)
      if(allocated(S0)) deallocate (S0)
      if(allocated(C0)) deallocate (C0)
      allocate(river(max_nriver,nnriver),
     & river_ic(max_nriver,nnriver),S0(max_nriver,nnriver),
     & C0(max_nriver,nnriver))
      read(90,*)
      do j=1,nnriver
          read(90,*) nriver
	    ! Read data
          do i=1,nriver
              read(90,*) river(i,j),river_ic(i,j),S0(i,j),C0(i,j)
          enddo
          !!! Sort the river from upstream to downstream !!!
      enddo
      close(90)
      
      
      if(kstdy.eq.1)then
          if(myrank==0) then
          if(niter==0) then
         write(string,*) 'calculating steady state adjoint ',
     &                   'for stress ',kct
         CALL PRINTMESSAGE(trim(adjustl(string)))
         CALL PRINTMESSAGE_5(trim(adjustl(string)))
          endif
          endif
c         elapsed=timef()
c         print*,elapsed, ' milliseconds'
* calculate steady state adjoint sensitivity for all h data locations
      if(fflag/=1 .and. kct/=1) then
        ! No need to calculate Jph again if K and Ss do not change.
      else
         time=1
         call para_range(1,nhwdata,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nhwdata
            do j=1,nnode
               p(j)=pms(j,1)
               p1(j)=0.
               Q1(j)=Q1ms(j,1)
               Q2(j)=Q2ms(j,1)
               tn(j)=tnms(j,1)
            enddo
      
            lochdata=nint(hdata(i-1+ndb,1))  ! nint(5.7)=6.0, nint(5.3)=5.0
            typehdata=porw(i-1+ndb)
            
C---- Generate terms of matrix equation
            if(ModDims23==2)
     & CALL MATRIX_f(Cang,a,Dt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
            if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,DT,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
      
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
          if(ModDims23==2)
     & CALL AdjointSource(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
          if(ModDims23==3)
     & CALL AdjointSource3D(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      
C---- Incorporating prescribed head boundary conditions
      !CALL SPECIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      CALL SPECIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
C---- Solve adjoint state variable spatial distribution
    !  CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
      CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
      
            do j=1,nnode
               adj_f(j,1)=b(j)
            enddo

          !  if(iout.ge.3)then
          !     do j=1,nnode
          !        write(39,*) j,adj_f(j,1)
          !     enddo
          !  endif 
          !open(777,file='adj_f.dat')
          !do j=1,nnode
          !write(777,'(F12.8)') adj_f(j,1)
          !enddo
          !close(777)
      
C---- Steady State Jfh, Jah, Jnh sensitivity
!         if (momFlag==1) then !JM1S
!	   call	SensiJM1S(i,nelem,nnode,pms,adj_f,maxnhwdata,
!    + x,y,z,nodmat,nts,nus,JM1S,Moment0)
!	else 
            if(fflag==1) then
              if(porw(i)=='p') then
                if(ModDims23==2) 
     &          call SensiJfhSteady(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
                if(ModDims23==3) 
     &          call SensiJfhSteady_3D(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,z,Jfh,pms,adj_f,i,nus,nts_inv)
              elseif(porw(i)=='q1') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,1)
                !Jfh(:,i)=abs(Jfh(:,i))/abs(Q1(hdata(i,1))) ! log flux
              elseif(porw(i)=='q2') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,2)
                !Jfh(:,i)=abs(Jfh(:,i))/abs(Q2(hdata(i,1))) ! log flux
              endif
            endif
            ! Estimate pumping yuli 2016.05.17
            if(pflag==1) then
              call SensiJphSteady(nnode,maxnhwdata,adj_f,i,nts_inv,Jph)
            endif
            
         enddo ! End of do i=1,nhwdata
      
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(fflag==1) call SendInfo_r8_pms(nprocs,Jfh,nelem,
     & maxnhwdata,nhwdata)
         if(pflag==1) call SendInfo_r8_pms(nprocs,Jph,nnode*ntpump,
     & maxnhwdata,nhwdata)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif ! End of if(fflag/=1 .and. sflag/=1 .and. aflag/=1 .and. nflag/=1 .and. kct/=1) then
!************************************************************      
* end of the nhwdata pressure head data loop for steady state
*************************************************************
      else
         if(myrank==0) then
           if(niter==0) then
             write(string,*) 
     & 'calculating transient state adjoint for stress ',kct
             CALL PRINTMESSAGE(trim(adjustl(string)))
             CALL PRINTMESSAGE_5(trim(adjustl(string)))
           endif
         endif
         
         if(fflag==1 .or. sflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data   
         call para_range(1,nobwell,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nobwell
            if(niter==0) then
            !call cpu_time(time_start)
            !write(*,*) time_start
		  WRITE (string,'("Calculate sensitivity of node ", I6,3XA2)')
     c noloc(i),porw(i)
            CALL PRINTMESSAGE(trim(adjustl(string)))
            endif
            
            do j=1,nnode
               p1(j)=0.
            enddo
* solve adjoint state backwards in time from data collection time to 
* initial condition time.  
          toltime=timehdata(nob(i,notime(i))-1+ndb)
            
		inversetime(1)=toltime
	    !do j=1,nelem
	    !    adj_f(j,1)=0.0
	    !enddo
		la=1
		ddt=dt
          
          ! otime: Time steps that must be calculated for adjoint variable. It is reverse timehdata.
          ! toltime: Max obs time in timehdata at single well single stress.
          ! notime: Number of time in timehdata.
          ! timehdata: Time which has observed head.
          ! inversetime: Adjoint variable calculation time steps.
          
          do j=1, notime(i)
              otime(j)=toltime-timehdata(nob(i,j)-1+ndb)
          enddo
          
          do k=1,nfor
          	if(dabs(fortime(k)-inversetime(1))<0.001*dt) exit
          enddo
          do j=1,nnode
              p(j)=pms(j,k)
          enddo
          
          ! No need the following when flow condition is fully sat.
          !do k=1,maxnhwdaet
          !	if(dabs(outtim(k)-inversetime(1))<0.001*dt) exit
          !enddo
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          
          lochdata=noloc(i)
          typehdata=porw(i)
          nt=1
          do while( toltime>=0)
              !if(myrank==0) write(*,*) toltime
* time is used as a flag here, time =1 and the adjoint gets pinged
               if(toltime.eq.inversetime(1))then
                  time=1
               else
                  time=-1
               endif
          
               tdt=ddt
               if(dabs(otime(nt)-toltime+ddt)<0.0001*dt) then
                    nt=nt+1
               elseif(  toltime-ddt<otime(nt) )then
                    tdt=toltime-otime(nt)
                    nt =nt+1            
               endif
               if(toltime<tdt) tdt =toltime
               
              ! If toltime=0
              if(tdt==0) then
                do j=1,nnode
                  adj_f(j,la)=adj_f(j,la-1)
                  p1(j)=adj_f(j,la-1)
                enddo 
                exit
              endif
* time is used as a flag here, time =1 and the adjoint gets pinged
               
              ! Solve AX=B for adjoint variable.
              if(ModDims23==2) 
     &          CALL MATRIX_f(Cang,a,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
              if(ModDims23==3) 
     &          CALL MATRIX_f3D(CC,A,B,tdt,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
               
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2) 
     & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3) 
     & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)

		!call SPeCIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
          call SPeCIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Its,
     & P,p1,ppp,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver,river_ic(:,j),S0(:,j),C0(:,j),
     & 1,Q)
      enddo
      
    !   CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
          ! Orthomin
               CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,
     *                       NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
        
               do j=1,nnode
                 adj_f(j,la)=b(j)
                  p1(j)=b(j)
               enddo
               
               if(dabs(toltime)<0.0001*dt) exit
            la=la+1
            toltime=toltime-tdt
            inversetime(la)=toltime   
			ddt=ddt*dtmul
              if(ddt>dtmax) ddt=dtmax
          enddo ! End of do while( toltime>=0)
          
            ! If have multiple stress,
            ! use the longest obs time as the initial condition for 
            ! the calculation of adjoint state variable to save computation time.
            ! If the dt is fixed, J will remain the same.
            ! If the dt is not fixed,
            ! the J at the final obs time will slightly differ from using the actual
            ! longest obs time. 
            ! (In my test, the max J difference is 0.39% ans min is -0.05%)
            ! Thus, the estimated result will be slightly worse at the same iteration.
            ! yu-li 2016.07.26
            
* This is the end of the adjoint timestep back to initial condition
* Call matrix_f to set up alteradjoint (second equation for i.c.)
* set up load vector which consists of adj_f(j,0) and storage term	
* Do the integration over elememts for sensitivity hdata to f
* for alteradjoint Jfh term
        do kk=1,notime(i)
         ! Calculate adji
         ! 
         ! Although Jfh is gotten from different time increments, 
         ! the trend of Jfh is similar with the Jfh got from identical time increments.
         ! So it is ok to use different time increments (dt*dtmul)
         ! to calculate Jfh and save some computation time.
!         adji(:,:)=0 ! No need to set to zero.
            
          ! Interpolate adji with same time interval from adj_f.
    !      call sample(otime(kk),fortime,nfor,dt,la,inversetime,nnode,
    ! * nts,nts_inv,ntt,pms,ppp,adj_f,adji)
    !      dt_adj(:)=dt
          
          ! Interpolate adji with varying time interval to speed up the integration
          call sample_FullySat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,pms,ppp,adj_f,adji,
     * dt_adj,dtmul,dtmax)
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          !open(777,file='adj_f.dat')
          !do j=1,nnode
          !write(777,'(<la>(2XF12.8))') (adj_f(j,n),n=1,la)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(777,file='adj_f'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (adj_f(j,n),n=1,ntt)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(unit=777,file='adji'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (adji(j,n),n=1,ntt)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(unit=777,file='ppp'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(<ntt>(2XF12.8))') (ppp(j,n),n=1,ntt)
          !enddo
          !close(777)
          
          ! Adjoint Variable
          ! adj_0 = Spatial integration term. Initial condition term.
          ! adj_f = Spatial and temporal integration term. t=0 term.
          ! adji = Spatial and temporal integration term. t>0 term.
          
!*********calculate Jfh (h: Pressure head; f: K )
          if(fflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p') then
                if(ModDims23==2) 
     &          call SensiJfhTransient2(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
                if(ModDims23==3) 
     &          call SensiJfhTransient2_3D(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,z,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q1') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     & nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,1,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q2') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     &			nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,2,dt_adj)
              endif
          endif
          
          ! Calculate Jsh (h: Pressure head; S: storage )
	    if (sflag==1) then
            ! Jsh, Jsq1, Jsq2, Jsq, Jsw have identical formulas.
            if(ModDims23==2) 
     &          call SensiJsh(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jsh,dt_adj)
            if(ModDims23==3) 
     &          call SensiJsh_3D(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,z,ppp,pmsic,adji,Jsh,dt_adj)
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
	    if (tsflag==1) then
            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
          endif
          endif
        enddo   ! End of do kk=1,notime(i)
      !call cpu_time(time_end)
      !write(*,*) time_end
      !write(*,*) time_end-time_start
      enddo     ! End of do i=1,nobwell
      
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(fflag==1) call SendInfo_r8_Jfh(nprocs,Jfh,nelem,maxnhwdata,
     & nobwell,notime)
         if(sflag==1) call SendInfo_r8_Jfh(nprocs,Jsh,nelem,maxnhwdata,
     & nobwell,notime)
         if(tsflag==1) call SendInfo_r8_Jfh(nprocs,Jtsh,nelem,
     & maxnhwdata,nobwell,notime)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif
      !open(777,file='Jfh.dat')
      !do i=1,nmat
      !    write(777,'(30(2XF13.9))') (Jfh(i,k),k=1,notime(1))
      !enddo
      !close(777)
      
* end of the nhwdata pressure head data loop for transient adjoint 
* state sensitivity
!************************************************************
!************************************************************  
      endif    ! End of if for kstdy
      
      
      endsubroutine FullySatAdjoint2
      
      
      subroutine VariableSatAdjoint(A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,
     * XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * sflag,fflag,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,        !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,mband,nelem,nts,nhwdata,
     & kprob,kstdy,iout,its,kfltyp,kode,lump,nconct,ntotal,
     & nvar,ndiag,locate,ndb,nodmat,linearpert,ids,mxprnt
      integer nts_inv
	real*8 dt,p,pms,p1,cang,q,sang(Nelem),x,y,epsf,avghead,
     & te,tmax,tn,timkod
      
      integer i,j,k,m,n
      integer nus,niter
      
      parameter(maxnd=20000)
      CHARACTER*10 STORE(2)
	character*128 string
      character*2 porw(maxnhwdata)
      REAL*8 A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,XVEC
      DIMENSION A(NNODE,MBAND),B(NNODE),
     * Cang(NELEM),
     * DECOMP(NNODE,MBAND),KODE(NNODE),
     * LOCATE(NNODE),NCONCT(NNODE,MBAND),NDIAG(NNODE),
     * Nodmat(Nelem,9),NTOTAL(NNODE),
     * P(NNODE),PVEC(NNODE),P1(NNODE),Q(NNODE),QVEC(NNODE),
     * RVEC(NNODE),SVEC(NNODE),TE(NELEM),TN(NNODE),
     * X(NNODE),XVEC(NNODE),Y(NNODE),pms(nnode,nts_inv)

      real*8 pg(8),adj(8),elapsed,timef
      real*8 adj_f(nnode,nts_inv),adj_0(nnode)
      
      real*8 Jfh(nelem,maxnhwdaet)
	real*8 Jsh(nelem,maxnhwdaet)
      real*8 Jah(nelem,maxnhwdaet)
      real*8 Jnh(nelem,maxnhwdaet)
      real*8 Jtsh(nelem,maxnhwdaet)
      real*8 Jtrh(nelem,maxnhwdaet)
      
      real*8 hdata(maxnhwdata,2)
      real*8 pmsic(nnode)
      integer lochdata,lhdata(maxnhwdata),TIME

!	storage variables
	integer ntt,la,nfor
      
      logical found
      integer kk,ne,nn,nt
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499)   !yu-li changes from 100 to current number. Should be larger than "numtim". 
	real*8 otime(1499)                             !yu-li changes from 100 to current number. Should be larger than "numtim". 
	character*2 notype(maxnhwdaet)
      
      real*8 timehdata(maxnhwdata)
	real*8 dtmul,dtmax,toltime,ddt,tdt
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),
     * inversetime(nts_inv),fortime(nts)
      
      integer nmat,MatGridNum  !Rubin
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Jfh_zone(nmat,maxnhwdata)
      real*8 Jsh_zone(nmat,maxnhwdata)
      real*8 Jah_zone(nmat,maxnhwdata)
      real*8 Jnh_zone(nmat,maxnhwdata)
      real*8 Jtsh_zone(nmat,maxnhwdata)
      real*8 Jtrh_zone(nmat,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph(nnode*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      integer mm,mmm
      
      integer gg
      real*8 tmp_Jph(nnode*(10000+ntpump),1)
      real*8 adjoint_time_step(nts+100,nobwell)
      real*8 tmp_timehdata(maxnd)
      integer tmp_notime(maxnd)
      real*8 tmp_otime(maxnd)
      
      ! Find out greatest common divisor
      real*8 NA,NB,ngcd
      
      integer section,atsc
      integer tmp_rows,tmp_rowe,rows,rowe
      real*8 tmp_pumpt(ntpump+1)
      integer adjoint_time_step_category(nts+100,nobwell)
      
      integer ne2
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer kct,NNodeMat,NodMatMat(nmat,9)
      
      ! Flux observed data
      integer maxnhwdaet
      real*8 outtim(maxnhwdaet)
      real*8 Q1(nnode),Q2(nnode)
      real*8 Q1ms(nnode,maxnhwdaet)
      real*8 Q2ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 time_start,time_end
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 dt_adj(nts_inv)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! River
      integer, allocatable :: river(:,:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nriver,nnriver,max_nriver
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! River
      open(unit=90,file='river.dat')
      read(90,*) nnriver
      max_nriver=0
      do i=1,nnriver
          read(90,*) nriver
          if(nnriver>max_nriver) max_nriver=nriver
          do j=1,nriver
              read(90,*)
          enddo
      enddo
      rewind(90)
      if(allocated(river)) deallocate (river)
      if(allocated(river_ic)) deallocate (river_ic)
      if(allocated(S0)) deallocate (S0)
      if(allocated(C0)) deallocate (C0)
      allocate(river(max_nriver,nnriver),
     & river_ic(max_nriver,nnriver),S0(max_nriver,nnriver),
     & C0(max_nriver,nnriver))
      read(90,*)
      do j=1,nnriver
          read(90,*) nriver
	    ! Read data
          do i=1,nriver
              read(90,*) river(i,j),river_ic(i,j),S0(i,j),C0(i,j)
          enddo
          !!! Sort the river from upstream to downstream !!!
      enddo
      close(90)
      
      
      if(kstdy.eq.1)then 
          if(myrank==0) then
              if(niter==0) then
                  write(string,*) 'calculating steady state adjoint ',
     &                   'for stress ',kct
                  CALL PRINTMESSAGE(trim(adjustl(string)))
                  CALL PRINTMESSAGE_5(trim(adjustl(string)))
              endif
          endif
        
c         elapsed=timef()
c         print*,elapsed, ' milliseconds'
* calculate steady state adjoint sensitivity for all h data locations
      if(fflag/=1 .and.  
     &     aflag/=1 .and. nflag/=1 .and. kct/=1) then
        ! No need to calculate Jph again if K and Ss do not change.
      else
         time=1
         call para_range(1,nhwdata,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nhwdata
            do j=1,nnode
               p(j)=pms(j,1)
               p1(j)=0.
               Q1(j)=Q1ms(j,1)
               Q2(j)=Q2ms(j,1)
               tn(j)=tnms(j,1)
            enddo   
            lochdata=nint(hdata(i-1+ndb,1))  ! nint(5.7)=6.0, nint(5.3)=5.0
            typehdata=porw(i-1+ndb)
* check if the adjoint has already been calculated here
! Turn off by yuli start
!            do j=1,i-1
!               if(nint(hdata(j-1+ndb,1)).eq.lochdata)then
!                 if(fflag==1) then
!                  do n=1,nelem
!                     Jfh(n,i)=Jfh(n,j)
!                     Jfw(n,i)=Jfw(n,j)
!                  enddo
!                 endif 
!                 if(aflag==1) then
!                  do n=1,nelem
!                     Jah(n,i)=Jah(n,j)
!                     Jaw(n,i)=Jaw(n,j)
!                  enddo
!                 endif
!                 if(nflag==1) then
!                  do n=1,nelem
!                     Jnh(n,i)=Jnh(n,j)
!                     Jnw(n,i)=Jnw(n,j)
!                  enddo
!                 endif
!                  go to 69
!               endif
!            enddo
! Turn off by yuli end
            
C---- Generate terms of matrix equation
      if(ModDims23==2)
     & CALL MATRIX_f(Cang,a,Dt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
      if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,DT,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
      
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2)
     & CALL AdjointSource(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3)
     & CALL AdjointSource3D(Dt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)

C---- Incorporating prescribed head boundary conditions
      !CALL SPECIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      CALL SPECIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
C---- Solve adjoint state variable spatial distribution
    !  CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
      CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
            do j=1,nnode
               adj_f(j,1)=b(j)
            enddo
            !if(iout.ge.3)then
            !   do j=1,nnode
            !      write(39,*) j,adj_f(j,1)
            !   enddo
            !endif   
C---- Steady State Jfh, Jah, Jnh sensitivity
!         if (momFlag==1) then !JM1S
!	   call	SensiJM1S(i,nelem,nnode,pms,adj_f,maxnhwdata,
!    + x,y,z,nodmat,nts,nus,JM1S,Moment0)
!	else 
            if(fflag==1) then
              if(porw(i)=='p' .or.
     &           porw(i)=='w') then
                  if(Kfltyp==0 .and. unconfined==1) then
                      ! Unconfined
                call SensiJfhSteady_unconfined(nnode,nelem,maxnhwdata,
     & nodmat,kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
                  else
                      ! Confined
                if(ModDims23==2)
     & call SensiJfhSteady(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,Jfh,pms,adj_f,i,nus,nts_inv)
                if(ModDims23==3)
     & call SensiJfhSteady_3D(nnode,nelem,maxnhwdata,nodmat,
     & kfltyp,x,y,z,Jfh,pms,adj_f,i,nus,nts_inv)
                  endif
              elseif(porw(i)=='q1') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,1)
              elseif(porw(i)=='q2') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,2)
              elseif(porw(i)=='q') then
                call sensiJfqSteady(adj_f,nelem,nodmat,pms,
     &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
     & Q1,Q2,i,Jfh,4)
              endif
            endif
            if(aflag==1) then
              if(porw(i)=='p') then
              call SensiJahSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jah,pms,adj_f,i,nus,nts_inv)
              elseif(porw(i)=='w') then
              call SensiJawSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jah,pms,adj_f,i,nus,nts_inv,lochdata)
              endif
            endif
            if(nflag==1) then
              if(porw(i)=='p') then
              call SensiJnhSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jnh,pms,adj_f,i,nus,nts_inv)
              elseif(porw(i)=='w') then
              call SensiJnwSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jnh,pms,adj_f,i,nus,nts_inv,lochdata)
              endif
            endif
            ! Estimate pumping yuli 2016.05.17
            if(pflag==1) then
              do n=1,nnode
                adj(1)=adj_f(n,1)
                Jph(n,i)=adj(1)
              enddo
            endif
      
 69         continue
         enddo ! End of do i=1,nhwdata

         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(fflag==1) call SendInfo_r8_pms(nprocs,Jfh,nelem,
     & maxnhwdata,nhwdata)
         if(aflag==1) call SendInfo_r8_pms(nprocs,Jah,nelem,
     & maxnhwdata,nhwdata)
         if(nflag==1) call SendInfo_r8_pms(nprocs,Jnh,nelem,
     & maxnhwdata,nhwdata)
         if(pflag==1) call SendInfo_r8_pms(nprocs,Jph,nnode*ntpump,
     & maxnhwdata,nhwdata)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif ! End of if(fflag/=1 .and. sflag/=1 .and. aflag/=1 .and. nflag/=1 .and. kct/=1) then
!************************************************************      
* end of the nhwdata pressure head data loop for steady state
*************************************************************
      else
        if(myrank==0) then
          if(niter==0) then
              write(string,*) 'calculating transient state adjoint ',
     &                   'for stress ',kct
              CALL PRINTMESSAGE(trim(adjustl(string)))
              CALL PRINTMESSAGE_5(trim(adjustl(string)))
          endif
        endif
        
      if(fflag==1 .or. sflag==1 .or. aflag==1 .or. nflag==1 .or.
     & tsflag==1 .or. trflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
         call para_range(1,nobwell,nprocs,myrank,istart,iend)
         do i=istart,iend
         !do i=1,nobwell
            if(niter==0) then
            !call cpu_time(time_start)
            !write(*,*) time_start
		  WRITE (string,'("Calculate sensitivity of node ", I6)')
     c			  noloc(i)
            CALL PRINTMESSAGE(trim(adjustl(string)))
            endif
            
		  do kk=1,notime(i) !!! Unsat. yuli test
                
              do j=1,nnode
                p1(j)=0.
              enddo
* solve adjoint state backwards in time from data collection time to 
* initial condition time.  
            
          !toltime=timehdata(nob(i,notime(i))-1+ndb) !!! Unsat. yuli test
          toltime=timehdata(nob(i,kk)-1+ndb) !!! Unsat. yuli test
            
		inversetime(1)=toltime
	    !do j=1,nelem
	    !    adj_f(j,1)=0.0
	    !enddo
		la=1
		ddt=dt
          
          ! otime: Time steps that must be calculated for adjoint variable. It is reverse timehdata.
          ! toltime: Max obs time in timehdata at single well single stress.
          ! notime: Number of time in timehdata.
          ! timehdata: Time which has observed head.
          ! inversetime: Adjoint variable calculation time steps.
          do j=1, notime(i)
              otime(j)=toltime-timehdata(nob(i,j)-1+ndb)
          enddo
          
          !!! Unsat. yuli test start
          !do k=1,nfor
          !	if(dabs(fortime(k)-inversetime(1))<0.001*dt) exit
          !    !if(dabs(fortime(k)-inversetime(1))<(10**-13)*dt) exit
          !enddo
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !!! Unsat. yuli test end
          lochdata=noloc(i)
          typehdata=porw(nob(i,kk)-1+ndb) !porw(nob(i,kk)-1+ndb) !!! Unsat. yuli test
          nt=1
          do while( toltime>=0)
              
          !!! Unsat. yuli test start
          do k=1,nfor
          	if(toltime-fortime(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              p(j)=pms(j,k)
          enddo
          do k=1,maxnhwdaet
          	if(toltime-outtim(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          !!! Unsat. yuli test end
              
              
* time is used as a flag here, time =1 and the adjoint gets pinged
               if(toltime.eq.inversetime(1))then
                  time=1
               else
                  time=-1
               endif
          
               tdt=ddt
               if(dabs(otime(nt)-toltime+ddt)<0.0001*dt) then
                    nt=nt+1
               elseif(  toltime-ddt<otime(nt) )then
                    tdt=toltime-otime(nt)
                    nt =nt+1            
               endif
               if(toltime<tdt) tdt =toltime
               
              ! If toltime=0
              if(tdt==0) then
                do j=1,nnode
                  adj_f(j,la)=adj_f(j,la-1)
                  p1(j)=adj_f(j,la-1)
                enddo 
                exit
              endif
* time is used as a flag here, time =1 and the adjoint gets pinged
               
              ! Solve AX=B for adjoint variable.
          if(ModDims23==2)
     & CALL MATRIX_f(Cang,a,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
          if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,tdt,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)

!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2)
     & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3)
     & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      
		!call SPeCIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
          call SPeCIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Its,
     & P,p1,ppp,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver,river_ic(:,j),S0(:,j),C0(:,j),
     & 1,Q)
      enddo
      
    !   CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
               CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,
     *                         NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
                 
               do j=1,nnode
                 adj_f(j,la)=b(j)
                  p1(j)=b(j)
               enddo   
               !if(iout.ge.3)then
               !   write(39,*) la
               !   do j=1,nnode
               !      write(39,*) j,adj_f(j,la)
               !   enddo
               !endif
               
               if(dabs(toltime)<0.0001*dt) exit
            la=la+1
            toltime=toltime-tdt
            inversetime(la)=toltime   
			ddt=ddt*dtmul
              if(ddt>dtmax) ddt=dtmax
          enddo ! End of do while( toltime>=0)
* This is the end of the adjoint timestep back to initial condition
* Call matrix_f to set up alteradjoint (second equation for i.c.)
* set up load vector which consists of adj_f(j,0) and storage term	
* Do the integration over elememts for sensitivity hdata to f
* for alteradjoint Jfh term
        !do kk=1,notime(i) !!! Unsat. yuli test
         ! Calculate adji
         !
         ! Although Jfh is gotten from different time increments, 
         ! the trend of Jfh is similar with the Jfh got from identical time increments.
         ! So it is ok to use different time increments (dt*dtmul)
         ! to calculate Jfh and save some computation time.
!         adji(:,:)=0 ! No need to set to zero.
            
          ! Interpolate adji with same time interval from adj_f.
          ! ppp contains head (pms) at each dt.
          ! adji contains adjoint state variable (adj_f) at each dt.
    !      call sample(otime(kk),fortime,nfor,dt,la,inversetime,nnode,
    ! * nts,nts_inv,ntt,pms,ppp,adj_f,adji)
    !      dt_adj(:)=dt
          
          ! Interpolate adji with varying time interval to accommodate 
          ! the nonlinearity nature.
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,pms,ppp,adj_f,adji,
     * dt_adj,dtmul,dtmax)
          
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          !write(nstr,*) kk
          !open(unit=777,file='adj_f'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(100(2XF12.8))') (adj_f(j,n),n=1,la)
          !enddo
          !close(777)
          !write(nstr,*) kk
          !open(unit=777,file='adji'//trim(adjustl(nstr))//'.dat')
          !do j=1,nnode
          !write(777,'(100(2XF12.8))') (adji(j,n),n=1,ntt)
          !enddo
          !close(777)
          
          ! Adjoint Variable
          ! adj_0 = Spatial integration term. Initial condition term.
          ! adj_f = Spatial and temporal integration term. t=0 term.
          ! adji = Spatial and temporal integration term. t>0 term.
          
!*********calculate Jfh (h: Pressure head; f: K )
          if(fflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p' .or.
     &           porw(nob(i,kk)-1+ndb)=='w') then
                  if(Kfltyp==0 .and. unconfined==1) then
                      ! Unconfined
                call SensiJfhTransient_unconfined(nnode,nelem,nts,
     & nts_inv,maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,
     & ntt,kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
                  else
                      ! Confined
                if(ModDims23==2)
     & call SensiJfhTransient2(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
                if(ModDims23==3)
     & call SensiJfhTransient2_3D(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,z,dt,Jfh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
                  endif
              elseif(porw(nob(i,kk)-1+ndb)=='q1') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     & nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,1,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q2') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     & nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,2,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='q') then
                call sensiJfqTransient(adj_f,nelem,nodmat,
     & nnode,x,y,Kfltyp,nts,nts_inv,maxnhwdata,
     & dt,pmsic,lochdata,ntt,kk,inversetime,ppp,adji,ne,la,otime,nus,
     & Q1,Q2,Jfh,4,dt_adj)
              endif
          endif
          ! Calculate Jsh (h: Pressure head; S: storage )
	    if (sflag==1)then
            ! Jsh, Jsq1, Jsq2, Jsq, Jsw have identical formulas.
            if(ModDims23==2)
     & call SensiJsh(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jsh,dt_adj)
            if(ModDims23==3)
     & call SensiJsh_3D(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,z,ppp,pmsic,adji,Jsh,dt_adj)
          endif
          if(aflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p') then
            call SensiJahTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jah,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='w') then
            call SensiJawTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jah,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              endif
          endif
          if(nflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p') then
            call SensiJnhTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jnh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='w') then
            call SensiJnwTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jnh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              endif
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
	    if (tsflag==1) then
            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
          endif
          else
          if(tsflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p' .or.
     &           porw(nob(i,kk)-1+ndb)=='q1' .or.
     &           porw(nob(i,kk)-1+ndb)=='q2' .or.
     &           porw(nob(i,kk)-1+ndb)=='q') then
            call SensiJtshTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtsh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='w') then
            call SensiJtswTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtsh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              endif
          endif
          endif
          if(trflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='p' .or.
     &           porw(nob(i,kk)-1+ndb)=='q1' .or.
     &           porw(nob(i,kk)-1+ndb)=='q2' .or.
     &           porw(nob(i,kk)-1+ndb)=='q') then
            call SensiJtrhTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtrh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              elseif(porw(nob(i,kk)-1+ndb)=='w') then
            call SensiJtrwTransient(nnode,nelem,nts,nts_inv,
     & maxnhwdata,nodmat,kfltyp,x,y,dt,Jtrh,pmsic,lochdata,ntt,
     & kk,adj_f,inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
              endif
          endif
          
         enddo   ! End of do kk=1,notime(i)
      !call cpu_time(time_end)
      !write(*,*) time_end
      !write(*,*) time_end-time_start
      enddo     ! End of do i=1,nobwell
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
         if(fflag==1) call SendInfo_r8_Jfh(nprocs,Jfh,nelem,maxnhwdata,
     & nobwell,notime)
         if(sflag==1) call SendInfo_r8_Jfh(nprocs,Jsh,nelem,maxnhwdata,
     & nobwell,notime)
         if(aflag==1) call SendInfo_r8_Jfh(nprocs,Jah,nelem,maxnhwdata,
     & nobwell,notime)
         if(nflag==1) call SendInfo_r8_Jfh(nprocs,Jnh,nelem,maxnhwdata,
     & nobwell,notime)
         if(tsflag==1) call SendInfo_r8_Jfh(nprocs,Jtsh,nelem,
     & maxnhwdata,nobwell,notime)
         if(trflag==1) call SendInfo_r8_Jfh(nprocs,Jtrh,nelem,
     & maxnhwdata,nobwell,notime)
         CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif
      endif ! End of if for kstdy
      
      endsubroutine VariableSatAdjoint
      
      subroutine FullySatAdjointTransientJph(A,B,DECOMP,PVEC,QVEC,RVEC,
     & SVEC,XVEC,cang,
     * sang,KODE,LOCATE,NCONCT,NDIAG,
     * NODMAT,NTOTAL,P,P1,Q,
     * TE,TN,X,Y,
     * EPSF,IDS,KPROB,LUMP,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,hdata,
     * iout,porw,
     * linearpert,lhdata,maxnhwdata,ndb,tmax,
     * timeHdata,Kfltyp,DT,its,nvar,
     *fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,       !Rubin
     & NNodeMat,NodMatMat,MatGridNum, !arguments related to zone are added by Rubin !20151113
     * pflag,Jph,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     & epsv,Angnrm,
     & nts_inv,
     & Q1ms,Q2ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,mband,nelem,nts,nhwdata,
     & kprob,kstdy,iout,its,kfltyp,kode,lump,nconct,ntotal,
     & nvar,ndiag,locate,ndb,nodmat,linearpert,ids,mxprnt
      integer nts_inv
	real*8 dt,p,pms,p1,cang,q,sang(Nelem),x,y,epsf,avghead,
     & te,tmax,tn,timkod
      
      integer i,j,k,m,n
      integer nus,niter
      
      parameter(maxnd=20000)
      CHARACTER*10 STORE(2)
	character*128 string
      character*2 porw(maxnhwdata)
      REAL*8 A,B,DECOMP,PVEC,QVEC,RVEC,SVEC,XVEC
      DIMENSION A(NNODE,MBAND),B(NNODE),
     * Cang(NELEM),
     * DECOMP(NNODE,MBAND),KODE(NNODE),
     * LOCATE(NNODE),NCONCT(NNODE,MBAND),NDIAG(NNODE),
     * Nodmat(Nelem,9),NTOTAL(NNODE),
     * P(NNODE),PVEC(NNODE),P1(NNODE),Q(NNODE),QVEC(NNODE),
     * RVEC(NNODE),SVEC(NNODE),TE(NELEM),TN(NNODE),
     * X(NNODE),XVEC(NNODE),Y(NNODE),pms(nnode,nts_inv)

      real*8 pg(8),adj(8),elapsed,timef
      real*8 adj_f(nnode,nts_inv),adj_0(nnode)
      
      real*8 hdata(maxnhwdata,2)
      real*8 pmsic(nnode)
      integer lochdata,lhdata(maxnhwdata),TIME

!	storage variables
	integer ntt,la,nfor
      
      logical found
      integer kk,ne,nn,nt
	integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499)   !yu-li changes from 100 to current number. Should be larger than "numtim". 
	real*8 otime(1499)                             !yu-li changes from 100 to current number. Should be larger than "numtim". 
	character*2 notype(maxnhwdaet)
      
      real*8 timehdata(maxnhwdata)
	real*8 dtmul,dtmax,toltime,ddt,tdt
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),
     * inversetime(nts_inv),fortime(nts)
      
      integer nmat,MatGridNum  !Rubin
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph(nnode*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      integer mm,mmm
      
      integer gg
      real*8 tmp_Jph(nnode*(10000+ntpump),1)
      real*8 adjoint_time_step(nts+100,nobwell)
      real*8 tmp_timehdata(maxnd)
      integer tmp_notime(maxnd)
      real*8 tmp_otime(maxnd)
      
      ! Find out greatest common divisor
      real*8 NA,NB,ngcd
      
      integer section,atsc
      integer tmp_rows,tmp_rowe,rows,rowe
      real*8 tmp_pumpt(ntpump+1)
      integer adjoint_time_step_category(nts+100,nobwell)
      
      integer ne2
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer kct,NNodeMat,NodMatMat(nmat,9)
      
      ! Flux observed data
      integer maxnhwdaet
      real*8 outtim(maxnhwdaet)
      real*8 Q1(nnode),Q2(nnode)
      real*8 Q1ms(nnode,maxnhwdaet)
      real*8 Q2ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 time_start,time_end
      
      real*8 epsv,Angnrm(nnode),Bq(Nnode)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3)
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
!*********calculate Jph (h: Pressure head; p: pumping )
      if(kstdy.eq.1)then
          ! Steady
         
      else
          ! Transient
      ! Currently, the following Jph code is developed based on single pumping event. yu-li
      !if(pflag==1) then
          !if(niter==0) call printmessage('Calculate Jph')
        ! Summing up Jph from tmp_Jph if estimating time varying pumping rate
        if(ntpump>1) then
          Jph(:,:)=0
          adjoint_time_step(:,:)=0
        
          tmp_pumpt(1)=0
          do i=1,ntpump
            tmp_pumpt(i+1)=pumpt(i)
          enddo
        
          ne2=0
        endif
        adji(:,:)=0
           
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
         do i=1,nobwell
            if(niter==0) then
		  WRITE (string,'("Calculate sensitivity of node ", I6,3XA2)')
     c			  noloc(i),porw(i)
            CALL PRINTMESSAGE(trim(adjustl(string)))
            endif
           !call cpu_time(time_start)
           !write(*,*) time_start
           do j=1,nnode
             p1(j)=0.
           enddo
* solve adjoint state backwards in time from data collection time to 
* initial condition time.  
          toltime=timehdata(nob(i,notime(i)))
          if(ntpump>1) toltime=tmax !!! tmax or max timehdata? !!! ntpump>=1?
          !toltime=timehdata(nob(i,1))
	    inversetime(1)=toltime
	    !do j=1,nelem
	    !    adj_f(j,1)=0.0
	    !enddo
		la=1
          
          ! Find out greatest common divisor
          ! dt should be identical when calculating adjoint state varaible.
          if(ntpump==1) then
          NA=dt
          ddt=NA
          else
          !NA=dt
          !do j=1,notime(i)
          !    NB=timehdata(nob(i,j))
          !    NA=ngcd(NA,NB)
          !enddo
          !do j=1,ntpump
          !    NB=pumpt(j)
          !    NA=ngcd(NA,NB)
          !enddo
          !ddt=NA
              
          ! To save some computational time, 
          ! use dt instead of greatest common divisor. !!! Need to be check. yu-li!!!
          if(dt>pumpt(1)) then
              NA=pumpt(1)
          else
              NA=dt
          endif
          ddt=NA
          endif
          
          ! otime: Time steps that must be calculated for adjoint variable. It is reverse timehdata.
          ! toltime: Max obs time in timehdata at single well single stress.
          ! notime: Number of time in timehdata.
          ! timehdata: Time which has observed head.
          ! inversetime: Adjoint variable calculation time steps.
          do j=1, notime(i)
              otime(j)=toltime-timehdata(nob(i,j))
          enddo
          
          ! Incorporate pumpt into otime
          ! Since we are going to estimate time varying pumping rate, we could only
          ! summing up Jph between the time interval which is going to be estimated.
          if(ntpump>1) then
            inversetime(1)=toltime
            do j=1, notime(i)
              tmp_timehdata(j)=timehdata(nob(i,j))
            enddo
            tmp_notime(i)=notime(i)
            do j=1,ntpump
              call sorttime(pumpt(j),tmp_timehdata,tmp_notime(i),9999)
            enddo
            ! tmp_otime: time must be calculated for adjoint variable.
            ! tmp_timehdata: including pumpt and timehdata.
            ! tmp_notime: number of time in tmp_timehdata.
            do j=1,tmp_notime(i)
              tmp_otime(j)=toltime-tmp_timehdata(j)
            enddo
          endif
          
          do k=1,nfor
          	if(dabs(fortime(k)-inversetime(1))<0.001*dt) exit
          enddo
          do j=1,nnode
              p(j)=pms(j,k)
          enddo
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-inversetime(1))<0.001*dt) exit
          enddo
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          lochdata=noloc(i)
          typehdata='p '!porw(nob(i,j))
          nt=1
          
          do while( toltime>=0)
* time is used as a flag here, time =1 and the adjoint gets pinged 
               if(toltime.eq.inversetime(1))then
                  time=1
               else
                  time=-1
               endif   
               tdt=ddt
               if(ntpump<=1) then
                 if(dabs(otime(nt)-toltime+ddt)<0.0001*dt) then
                    nt=nt+1
                 else if(  toltime-ddt<otime(nt) )then
                    tdt=toltime-otime(nt)
                    nt =nt+1            
                 endif
               else
                 if(dabs(tmp_otime(nt)-toltime+ddt)<0.0001*dt) then
                    nt=nt+1
                 else if(  toltime-ddt<tmp_otime(nt) )then
                    tdt=toltime-tmp_otime(nt)
                    nt =nt+1            
                 endif
               endif
               if(toltime<tdt) tdt =toltime
               
              ! If toltime=0
              if(tdt==0) then
                do j=1,nnode
                  adj_f(j,la)=adj_f(j,la-1)
                  p1(j)=adj_f(j,la-1)
                enddo 
                exit
              endif
              
               ! Solve AX=B for adjoint variable.
          if(ModDims23==2)
     & call MATRIX_f(Cang,a,tDt,b,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
     &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined)
          if(ModDims23==3)
     & CALL MATRIX_f3D(CC,A,B,tdt,KODE,KSTDY,LUMP,
     *         MBAND,NCONCT,NELEM,NNODE,NODMAT,NTOTAL,P,P1,Q,
     *         TIME,X,Y,Z)
                 
!-----Add adjoint source term for adjoint equation
      ! dObs/dh
      ! Obs could be head, flux, moisture......
      if(ModDims23==2)
     & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      if(ModDims23==3)
     & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
     & Kfltyp,lochdata,typehdata,
     & x,y,p,Q1,Q2)
      
             !CALL SPECIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
             CALL SPECIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
			

    !  CALL ILUCG(A,DECOMP,B,epsf,LOCATE,MBAND,NCONCT,NDIAG,NNODE,NTOTAL
    ! *          ,PVEC,QVEC,RVEC,SVEC,XVEC,P1,printmessage)
                  ! Orthomin
                 CALL ILUCG901(A,B,epsf,LOCATE,Mband,NCONCT,NDIAG,Nnode,
     *                         NTOTAL,P1)
      ! AGMG
      !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P1)
          
               do j=1,nnode
                 adj_f(j,la)=b(j)
                  p1(j)=b(j)
               enddo   
   
               if(dabs(toltime)<0.0001*dt) exit
               la=la+1
               	toltime=toltime-tdt
			inversetime(la)=toltime

              ddt=ddt*dtmul
              if(ddt>dtmax) ddt=dtmax
              
          enddo		 ! End of do while( toltime>=0)
* This is the end of the adjoint timestep back to initial condition
* Call matrix_f to set up alteradjoint (second equation for i.c.)
* set up load vector which consists of adj_f(j,0) and storage term
* Do the integration over elememts for sensitivity hdata to f
* for alteradjoint Jfh term

          ! Summing up Jph from tmp_Jph if estimating time varying pumping rate
          ! Find out which row in tmp_Jph belongs to which row in Jph.
          ! tmp_Jph: Stores sensitivity at each dt=NA increment.
          ! adjoint_time_step: Stores time step of each row in tmp_Jph.
          ! adjoint_time_step_category: 
          !        Stores info about which row in tmp_Jph belongs to which row in Jph.
          if(ntpump>1) then
            adjoint_time_step(:,i)=0
            do j=1,int(inversetime(1)/NA)
              adjoint_time_step(j,i)=NA*j
            enddo
          
            do j=1,int(inversetime(1)/NA) ! max row of adjoint_time_step
              do k=1,ntpump
                if(adjoint_time_step(j,i) > tmp_pumpt(k) .and. 
     &             adjoint_time_step(j,i) <= tmp_pumpt(k+1)) then
                  adjoint_time_step_category(j,i)=k
                  exit
                endif
              enddo
            enddo
          endif

          ! Calculate J for each obs time which has head measurement.
            do kk=1,notime(i)
         ! Interpolate adji with same time interval from adj_f.
!         adji(:,:)=0 ! No need to set to zero.
       call sample_pump(otime(kk),pms,fortime,nfor,dt,adj_f,la,
     *	inversetime,adji,ppp,nts,nts_inv,nnode,ntt,NA)
       
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          
            if(ntpump==1) then
                ne=nob(i,kk)
            else
                if(tmax/NA>10000+ntpump) then
                    write(string,*) 'Please enlarge ',
     &'tmp_Jph matrix size greater than tmp_Jph(',tmax/ddt,',1)'
                    CALL PRINTMESSAGE(string)
                    write(string,*) 'tmax = ',tmax,'ddt = ',ddt
                    CALL PRINTMESSAGE(string)
                endif
                !ne=ne+1
                ne=1
                tmp_Jph(1:nnode*tmax/NA,ne)=0
                ne2=ne2+1
            endif
	    !open(777,file='adj_f.dat')
          !do j=1,nnode
          !write(777,'(100(2XF12.8))') (adj_f(j,n),n=1,la)
          !enddo
          !close(777)
          !open(777,file='adji.dat')
          !do j=1,nnode
          !write(777,'(100(2XF12.8))') (adji(j,n),n=1,la)
          !enddo
          !close(777)
          ! Adjoint Variable
          ! adj_0 = Spatial integration term. Initial condition term.
          ! adj_f = Spatial and temporal integration term. t=0 term.
          ! adji = Spatial and temporal integration term. t>0 term.
          if(pflag==1) then
              call SensiJphTransient(nnode,nts,nts_inv,maxnhwdata,
     & dt,tmax,ntt,kk,adj_f,adji,ne,la,inversetime,otime,
     & ntpump,Jph,tmp_Jph)
          elseif(pflag==2) then
              call SensiJohTransient(nnode,nts,nts_inv,maxnhwdata,
     & dt,tmax,ntt,kk,adj_f,adji,ne,la,inversetime,otime,
     & ntpump,Jph,tmp_Jph,
     & Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,Mband,
     & Nconct,Ndiag,Nelem,Nodmat,Ntotal,P,Pvec,Q,Qvec,Q1,Q2,Rvec,
     & Sang,Svec,X,Xvec,Y,unconfined)
          endif
          
              ! Summing up Jph from tmp_Jph if estimating time varying pumping rate
              if(ntpump>1) then
                ! Form Jph by summing up tmp_Jph.
                do section=1,int(inversetime(1)/NA) ! max row of adjoint_time_step
                  atsc=adjoint_time_step_category(section,i)
                  if(atsc<=0.001) goto 667
              
                  tmp_rows=(section-1)*nnode+1 ! row start
                  tmp_rowe=section*nnode       ! row end
                  rows=(atsc-1)*nnode+1        ! row start
                  rowe=atsc*nnode              ! row end
              
                  Jph(rows:rowe,ne2)=
     &            Jph(rows:rowe,ne2)+tmp_Jph(tmp_rows:tmp_rowe,ne)
              
667               continue
                enddo
              endif
	      enddo   ! End of do kk=1,notime(i)
      !call cpu_time(time_end)
      !write(*,*) time_end
      !write(*,*) time_end-time_start
      enddo     ! End of do i=1,nobwell
      !endif   ! End of if(pflag==1) then
      endif ! End of if(kstdy.eq.1)then
      ! Printout in matrix form
      !open(777,file='Jph.dat')
      !do i=1,nnode_pump*ntpump
      !    write(777,'(<maxnhwdata>(2XF10.6))') (Jph(i,k),k=1,maxnhwdata)
      !enddo
      !close(777)
      !open(777,file='Jph.dat')
      !do i=1,nnode_pump*ntpump
      !    write(777,'(<notime(1)>(2XF10.6))') (Jph(i,k),k=1,notime(1))
      !enddo
      !close(777)
      !open(777,file='tmp_Jph.dat')
      !do i=1,nnode*(150+ntpump)
      !    write(777,'(<maxnhwdata>(2XF10.6))') 
    ! &       (tmp_Jph(i,k),k=1,maxnhwdata)
      !enddo
      !close(777)
      
      endsubroutine FullySatAdjointTransientJph