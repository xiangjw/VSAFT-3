c	Jianwei xiang 12/2004
c	Modified for sle
      
      subroutine slemain(nprocs,myrank)
          !!DEC$ ATTRIBUTES DLLEXPORT :: slemain
          IMPLICIT NONE
          include 'mpif.h'
          EXTERNAL :: printmessage
          
          integer nprocs,myrank
          integer n,mmoc
          n=mmoc(printmessage,nprocs,myrank)
          return
      END subroutine slemain
      
      INTEGER(4) FUNCTION mmoc(printmessage,nprocs,myrank)
      use sle_dims
      USE material
!	  USE tra  !JSC,
	IMPLICIT NONE
      include 'mpif.h'
	EXTERNAL :: printmessage
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend
      
	INTEGER nosample,mreadh,mponly
      REAL*8 epsc,epsf,epsv,pulse
      REAL*8 tol,xic,xif
	real*8 psad,bigdif,dif,diflh
      
      ! Spatial variance of parameter
      real*8 evar,evars,evara,evarn,evarts,evartr
      real*8 pvar,pvars,pvara,pvarn,pvarts,pvartr
	real*8 tol1,tol2,tols1,tols2,tola1,tola2,toln1,toln2,
     & tolts1,tolts2,toltr1,toltr2
      real*8 tolv,tolh
      
      ! Cov model
      real*8 cx,cy,cz,var,
     & cxs,cys,czs,vars,
     & cxa,cya,cza,vara,
     & cxn,cyn,czn,varn,
     & cxts,cyts,czts,varts,
     & cxtr,cytr,cztr,vartr
      integer model,models,modela,modeln,modelts,modeltr
      
      ! Hard data
      integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
      real*8, allocatable :: fdata(:,:),sdata(:,:),adata(:,:),
     & vndata(:,:),tsdata(:,:),trdata(:,:)
      integer, allocatable :: lfdata(:),lsdata(:),ladata(:),lndata(:),
     & ltsdata(:),ltrdata(:)
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag ! Unsaturated parameter estimated flags.
      
	real*8  recovertime
	!character*64 filedata,
      integer i,j,k,m,N,kk
	integer nctimes,nhwdata,maxnhwdata,kct,ndb,nde
	!integer j1,j2,j3,j4,j5,j6,j7,i1,k1,k2,k3,k4,k5,k6,ii1,ii2,ii3
	integer Impulse,niter,linearpert,jonly,mconly
    !  INTEGER i2,i3,i4,i5,i6,i7,i8,i9,i10,i11,i12,i13
      INTEGER idbtc,idhead,ids,ihead,itermx  
    !  integer m2,m3,m4,m5,m6,m7,m8,m9,m10,m11,m12
    !  integer n2,n3,n4,n5,n6,n7,n8,n9,n10,n11,n12,n13,n14,n15,
    ! & n16,n17,n18,n19,n20,n21,n22,n23,n24,n25,n26,n27,n28,n29,
    ! & n30,n31,N32,n33,n34,n35
      INTEGER itschm,kfltyp,kprob,lump,mband,iflag,mxprnt,numt,
     &        ItLoop,nsolver,iout,iter,lastiter
      INTEGER nbndry,nbtc,nconc
      INTEGER nelem,nhead,nmat,nnode,nout,
     &        nvar,nts,max_nhead,max_nsourc
      integer, allocatable :: nsourc(:) !yu-li nsourc 2015.11.03
!	Modified By Jianwei Xiang, Define small number as 0
	REAL*8, PARAMETER :: dalta = 1.d-10
	!real*8 ,allocatable :: dbl(:),sng(:) 
	!integer, allocatable :: intg(:), neleob(:),ntobv(:) !JSC, add neleob(:),ntobv(:)
	integer, allocatable :: neleob(:),ntobv(:) !JSC, add neleob(:),ntobv(:)
      
      ! intg(:)
      integer, allocatable:: Kode(:),Kodec(:),Locate(:),
     & Nconct(:,:),Ndiag(:),Nelsrc(:),
     & Nodb(:),Nodbtc(:),Nodhead(:),Nodel(:,:),
     & nodmat(:,:),Ntotal(:)
      ! dbl(:),sng(:)
      real*8 ,allocatable:: A(:,:),B(:),Bq(:),Decomp(:,:),
     & Pvec(:),Qvec(:),Rvec(:),Svec(:),Xvec(:)
      real*8 ,allocatable:: Angnrm(:),Cang(:),Conc(:),Concp(:),
     & Concpn(:),Cs(:),Outtim(:),p(:),ppp(:),
     & p1(:),Q(:),Qsourc(:),Q1(:),Q2(:),Q3(:),Sang(:),
     & Solflx(:),Te(:),Tn(:),x(:),y(:),
     & Csourc(:),pms(:,:),pmsic(:)
    !  integer Kode(nnode),Kodec(nconc),Locate(nnode),
    ! & Nconct(nnode,mband),Ndiag(nnode),Nelsrc(max_nsourc),
    ! & Nodb(nbndry),Nodbtc(nbtc),Nodhead(nhead),Nodel(nnode,32),
    ! & nodmat(nelem,5),Ntotal(nnode)
    !  real*8 Angnrm(nnode),Cang(nelem),Conc(nconc),Concp(nconc),
    ! & Concpn(nconc),Cs(nconc),Outtim(mxprnt),p(nnode),ppp(nnode),
    ! & p1(nnode),Q(nnode),Qsourc(max_nsourc),Q1(nnode),Q2(nnode),
    ! & Sang(nelem),Solflx(nconc),Te(nelem),Tn(nnode),x(nnode),
    ! & y(nnode),Csourc(max_nsourc),pms(nnode,nts_inv),pmsic(nnode)
    !  real*8 A(nnode,mband),B(nnode),Bq(nnode),Decomp(nnode,mband),
    ! & Pvec(nnode),Qvec(nnode),Rvec(nnode),Svec(nnode),Xvec(nnode)
      
      ! CPU time
	real*8 time_begin,time_start,time_end,time_all
      
      ! Stablizer
	real*8 ferr,herr,werr
	integer nrec(20)
      logical devg(20)
	  
      integer count
	!	Set h data variables to be dynamically allocated
	integer,allocatable::lhdata(:),nhwdaet(:)
	real*8,allocatable::hdata(:,:),hdatait(:),backhdatait(:),ctimes(:)
	real*8, allocatable::timeHData(:)
	character*40,allocatable::observationame(:) !JSC,!JX, for oberservation name
	character*2,allocatable::porw(:)
      
	real*8,allocatable:: obvtime(:),obvhead_pressure(:,:),
     & obvhead_total(:,:),obvmoisture(:,:),obvconc(:,:),
     & obvfx(:,:),obvfy(:,:)
      
      !new variables for moment by Junfeng 03/2004 
	integer MomFlag    !0: zeroth moment; 1: first Moment
	real*8 PumpTime, SimuTime
	real*8, Allocatable::Moment0(:)
      
      !variables for time information
      ! Time step
      integer,allocatable::tomomaxred(:),tomonumtim(:)
	real*8,allocatable::TomoDT(:),tomoDTmax(:),tomodtmul(:),
     & TomoTMAX(:),tomotimkod(:)
      integer MAXRED
	real*8 DT,DTMAX,DTMUL,TMAX,timkod
      real*8 ddt
      integer numtim
      REAL*8, allocatable::tomoOuttim(:,:),tomoSimtim(:,:)
	REAL*8, allocatable::simtim(:) ! Should = Mxprnt.
      
      !variables for sources information
	integer,allocatable::TomoNcelsrc(:,:)
	real*8,allocatable::TomoQcsrc(:,:)
      real*8,allocatable::TomoCcsrc(:,:)
      real*8,allocatable::TomoStartTime(:,:)
      real*8,allocatable::TomoEndTime(:,:)
      real*8,allocatable::Tomotracstarttime(:,:)
      real*8,allocatable::tomotracendtime(:,:)
      real*8,allocatable::stime(:),etime(:) !JSC,!jx,2014, for source time,stime: start time;etime: end time; put in outtim in order
      real*8,allocatable::tracstime(:),tracetime(:)
      
	!variables for loop-iteration
	integer MaxLoop,comloop
      
	real*8 chisq(20),ohisq(20)
	real*8 L1,L2    ! Added by yu-li 2015.09.08
      real*8 avg1,avg2,L2_avg,std1,std2,L2_std,L2_cor
      
      ! Variable for adjoint calculation
	integer mlump,mtas,mvar  !JX, for Itel Complier
	logical found
	integer nobwell,nfor
	real*8 otime
	integer,allocatable:: noloc(:),notime(:),nob(:,:)
	real*8, allocatable::fortime(:),inversetime(:)
      character*2,allocatable:: notype(:)
      character*2 otype
      
      real*8,allocatable :: tmp_SATK(:,:) !yu-li add for obs/sim f scatter plot
      
      !yu-li add for validation obs/sim head scatter plot 2015.09.20 start
      integer validationFlag,iter_max_vali,Ks_validation,Ss_validation
      integer validation_iter
      real*8,allocatable :: validation_h(:,:),tmp_validation_h(:,:)
      real*8,allocatable :: kestimate(:,:),sestimate(:,:)
      real*8,allocatable :: obvhead_1(:)
      !yu-li add for validation obs/sim head scatter plot 2015.09.20 end
      
      real*8,allocatable ::  q_seepage_bc(:)	! Seepage face bc 2015.10.09
      integer InputCheckFlag
      integer temp
      integer nObvWellTecplot
      integer, allocatable :: ObvWellTecplot(:)
      character*20, allocatable :: ObvWellNameTecplot(:)
      character*20 VariableName
      
      ! Obwell start
      integer,allocatable :: nhead_all(:)
      integer,allocatable :: Nodhead_all(:,:)
      character*40,allocatable :: name_all(:,:)
      ! Obwell end
      
      ! Yu-Li 2016.01.11 Separate material and computational grid start.
      integer:: NNodeMat
      real*8, allocatable:: MatCenter(:,:)
      integer, allocatable:: NodMatMat(:,:)
      ! Yu-Li 2016.01.11 Separate material and computational grid end.
      
      ! Zonation, Material grid
      integer*8 isize
      integer MatGridNum
      real*8, allocatable:: Rhh(:,:),Rhh_backup(:,:)
      real*8, allocatable:: Rfh(:,:),Rsh(:,:),Rah(:,:),Rnh(:,:),
     & Rtsh(:,:),Rtrh(:,:)
      real*8, allocatable:: Jfh(:,:),Jsh(:,:),Jah(:,:),
     & Jnh(:,:),Jtsh(:,:),Jtrh(:,:)
	real*8, allocatable:: Rffr(:),Rssr(:),Raar(:),Rnnr(:),
     & Rtstsr(:),Rtrtrr(:)
      real*8, allocatable:: oldRffr(:),oldRssr(:),
     & oldRaar(:),oldRnnr(:),oldRtstsr(:),oldRtrtrr(:)
	real*8, allocatable:: Estf(:),ests(:),Esta(:),estn(:),
     & Estts(:),esttr(:)
	real*8, allocatable:: oldEstf(:),oldests(:),oldEsta(:),oldestn(:),
     & oldEstts(:),oldesttr(:)
      real*8, allocatable:: initk(:),initss(:),inita(:),initn(:),
     & initts(:),inittr(:)
      real*8, allocatable:: initRffr_dia(:),initRssr_dia(:),
     & initRaar_dia(:),initRnnr_dia(:),
     & initRtstsr_dia(:),initRtrtrr_dia(:),
     & initRppr_dia(:),initRoor_dia(:)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp
      real*8 cxp,cyp,ctp,varp
      real*8, allocatable::Rph_node(:,:),Rppr_node(:),Jph_node(:,:)
      real*8, allocatable::estp(:)
      real*8, allocatable::oldRppr(:),oldestp(:)
      real*8, allocatable:: initp(:)
      real*8, allocatable:: p_node(:)
      integer npdata
      integer, allocatable :: lpdata(:),pdata_In_pumpt(:)
      real*8, allocatable :: pdata(:,:)
      real*8 evarp,em
      real*8 tolp1,tolp2,pvarp
      integer ntpump ! Number of increment of pumping rates to be estimated
      real*8, allocatable :: pumpt(:),pumptCenter(:)
      integer*8 Rppr_size
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Pumping location and pumping rate estimation yu-li 2016.06.29 start
      integer pflag2,pflag3
      integer nnode_pump,ggggg
      real*8, allocatable::Jph_node_pump(:,:),Jph_node_x(:,:),
     & Jph_node_y(:,:),tmp_Jph_node_pump(:,:),tmp_Jph_node_x_pump(:,:),
     & tmp_Jph_node_y_pump(:,:),Jph_node_x_pump(:,:),
     & Jph_node_y_pump(:,:)
      integer, allocatable::node_to_be_est_pump(:)
      integer, allocatable::previous_node_to_be_est_pump(:)
      real*8, allocatable::estp_node_pump(:),previous_estp_node(:)
      real*8, allocatable::backcovar(:,:)
      
      real*8 tmp,x_shift,y_shift
          
      ! Pumping location and pumping rate estimation yu-li 2016.06.29 end
      
      ! Effective field (assume to be homogeneous)
      integer HomoFlag,oldnmat,nzone
      real*8 em2
      
      ! Adjoint state variable. yu-li 2016.07.26 start
      ! Fully sat. flow.
      integer nts_inv
      integer nObvWellAdj
      integer, allocatable:: ObvWellAdj(:),la_AllObvwell(:)
      real*8, allocatable:: adj_f_AllObvwell(:,:,:),
     & ObvWellAdjTime(:),ObvWellAdjTimeAll(:,:),
     & inversetime_AllObvwell(:,:)
      character*2, allocatable:: ObvWellAdjporw(:)
      integer SatAdjDoneFlag
      ! Adjoint state variable. yu-li 2016.07.26 end
      
      ! Flux. Measurement is flux.
      integer maxnhwdaet
      real*8, allocatable::tmp_hdata(:,:)
      real*8, allocatable:: Q1ms(:,:),Q2ms(:,:),Q3ms(:,:)
      
      ! Moisture. Measurement is moisture.
      real*8, allocatable:: tnms(:,:)
      
      ! Parallel forward
      real*8, allocatable:: pms_all(:,:,:),Q1ms_all(:,:,:),
     & Q2ms_all(:,:,:),tnms_all(:,:,:),fortime_all(:,:),pmsic_all(:,:)
      integer, allocatable:: nfor_all(:),kode_all(:,:)
      real*8, allocatable:: cms_all(:,:,:),Q3ms_all(:,:,:),
     & cmsic_all(:,:)
      integer, allocatable:: kodec_all(:,:)
      
      ! Initial and boundary condition for tracer
      real*8, allocatable:: cms(:,:),cmsic(:)
      
! End of declarations inserted by SPAG

      CHARACTER*264 filgrid,filout,filprob,filnxy,filncn,
     &filnbndy,filnbc,filnmat,filsource,filsim,filtime,
     &filobwell,filobv,filsle,filebc,filprior,filehdata,
     &filefdata,filesdata,filfout,filsout,filhout,filMatElement
      LOGICAL retlog
      CHARACTER*128 string
      CHARACTER*64 nstr
      
      ! Restart
      integer Restart_Flag
      CHARACTER*20 title(20)
      integer WriteOption,restart_niter
      CHARACTER*400 path_restart,tmp_nstr
      
      ! fft compression
      integer fftFlag,ncompfft
	real*8, allocatable:: Rffr_fft(:,:,:),Rssr_fft(:,:,:),
     & Raar_fft(:,:,:),Rnnr_fft(:,:,:),Rtstsr_fft(:,:,:),
     & Rtrtrr_fft(:,:,:)
      real*8, allocatable:: oldRffr_fft(:,:,:),oldRssr_fft(:,:,:),
     & oldRaar_fft(:,:,:),oldRnnr_fft(:,:,:),oldRtstsr_fft(:,:,:),
     & oldRtrtrr_fft(:,:,:)
	real*8, allocatable:: Rffr_dia(:),Rssr_dia(:),Raar_dia(:),Rnnr_dia(:),
     & Rtstsr_dia(:),Rtrtrr_dia(:),Rppr_dia(:),Roor_dia(:)
      
      ! Different observed state variable type
      integer nrec_sub,nobs,maxnhwdata_sub,nObvWellAdj_sub
      real*8 ohisq_sub,chisq_sub,werr_sub,werr_sub2(20)
      character*2 sletype1,sletype2
      logical devg_sub
      integer, allocatable:: nhwdaet_sub(:),ObvWellAdj_sub(:)
      real*8, allocatable:: hdata_sub(:,:),timehdata_sub(:),
     & hdatait_sub(:),ObvWellAdjTime_sub(:),
     & ObvWellAdjTimeAll_sub(:,:)
      character*2, allocatable:: porw_sub(:),ObvWellAdjporw_sub(:)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,modelBCH
      real*8 cxBCH,cyBCH,ctBCH,varBCH
      real*8, allocatable::Roh_node(:,:),Roor_node(:),Joh_node(:,:)
      real*8, allocatable::estBCH(:)
      real*8, allocatable::oldRoor(:),oldestBCH(:)
      real*8, allocatable:: initBCH(:)
      real*8, allocatable:: BCH_node(:)
      integer nBCHdata
      integer, allocatable :: lBCHdata(:),BCHdata_In_BCHt(:)
      real*8, allocatable :: BCHdata(:,:)
      real*8 evarBCH
      real*8 tolBCH1,tolBCH2,pvarBCH
      integer ntBCH ! Number of increment of pumping rates to be estimated
      real*8, allocatable :: BCHt(:),BCHtCenter(:)
      integer*8 Roor_size
      
      integer nnode_BCH
      real*8, allocatable::Joh_node_pump(:,:),
     & tmp_Joh_node_pump(:,:)
      integer, allocatable::node_to_be_est_BCH(:)
      !real*8, allocatable::estp_node_pump(:)
      ! Estimate boundary head yuli 2017.10.16
      
      ! Horizontal unconfined aquifer
      integer unconfined ! 1: unconfined. 0: confined.
      
      ! Reset kode
      integer, allocatable:: kode_backup(:),kodec_backup(:)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 varh
      real*8, allocatable:: Rhhr(:,:),oldRhhr(:,:),Rhhr_dia(:),
     & esth(:),oldesth(:),inith(:)
      
      ! 3-D
      real*8, allocatable:: z(:),cc(:,:,:)
      
      ! ROSLE
      logical irglr
      integer nkl
      real*8 delta(10)
	real*8,allocatable:: gf(:,:),lamdaf(:),Hfh(:,:)
	real*8,allocatable:: gs(:,:),lamdas(:),Hsh(:,:)
	real*8,allocatable:: ga(:,:),lamdaa(:),Hah(:,:)
	real*8,allocatable:: gn(:,:),lamdan(:),Hnh(:,:)
	real*8,allocatable:: gts(:,:),lamdats(:),Htsh(:,:)
	real*8,allocatable:: gtr(:,:),lamdatr(:),Htrh(:,:)
	real*8,allocatable:: gp(:,:),lamdap(:),Hph(:,:)
      
      ! LU Decomposition
      integer MethodFlag
      real*8,allocatable:: L(:,:) ! Could store half of matrix as Rffr !!! Yu-Li 2017.05.02
      
      ! QR Decomposition
      real*8,allocatable:: cQR(:),aQR(:,:)
      
      real*8,allocatable:: tmp2(:)
      
	real*8,allocatable:: Rffr2(:,:),lamda_full(:),g_full(:,:)
	real*8 xdl,ydl,zdl,xcen,ycen,zcen
	real*8 covmod_3D
      
      integer nus
      integer,allocatable:: count2(:)
      
      ! Forward solver parallel
      integer ForParaFlag ! 0: nctimes parallel. 1: solver parallel.
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! KLE Perturbation or Adjoint
      integer PertAdj
      
      ! Whether use this type of data or not.
      ! 1: use. 0: no use.
      integer rp,rq1,rq2,rq3,rq,rw,rc,rcq
      
      ! Karst conduit
      integer ninlet,nkarst
      integer, allocatable :: karst(:),inlet(:)
      real*8 dist_keep,dist,randnum
      
      ! ERT
	real*8,allocatable:: Hfh2(:,:),Hsh2(:,:),Jfh2(:,:),Jsh2(:,:)
      
      ! Rffr option
      integer Covoption
      
      ! Printout Rff,Rhh
      character*3 Filename
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nCompElemCenterValue
      real*8,allocatable::  CompElemCenterValue(:,:)
      integer nx,ny,nz ! Number of element in xyz directions
      real*8,allocatable::  CompElemCenter(:,:),CompElemCenter2(:,:,:) ! Link MatCenter to element number
      
      real*8,allocatable:: tmp_SATK2(:,:) ! Material element.
      
      
      ! Size hard-data, pumping and boundary-head arrays from input.
      call set_maxnd()
      allocate(fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),
     & vndata(maxnd,2),tsdata(maxnd,2),trdata(maxnd,2),
     & pdata(maxnd,2),pumpt(maxnd),pumptCenter(maxnd),
     & BCHdata(maxnd,2),BCHt(maxnd),BCHtCenter(maxnd))
      allocate(lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd),lpdata(maxnd),
     & pdata_In_pumpt(maxnd),lBCHdata(maxnd),BCHdata_In_BCHt(maxnd))
      allocate(ObvWellTecplot(maxnd),ObvWellNameTecplot(maxnd))
      ObvWellTecplot=0; ObvWellNameTecplot=' '
      fdata=0; sdata=0; adata=0; vndata=0; tsdata=0; trdata=0
      pdata=0; pumpt=0; pumptCenter=0; BCHdata=0; BCHt=0; BCHtCenter=0
      lfdata=0; lsdata=0; ladata=0; lndata=0; ltsdata=0; ltrdata=0
      lpdata=0; pdata_In_pumpt=0; lBCHdata=0; BCHdata_In_BCHt=0

      ! Build ModDims23
      if(myrank==0) then
          call check_input2(ModDims23)
      endif
c-------Printout message
      if(myrank==0) open(5,file='O-printmessage.dat')
         
c-------read functions
      open(777,file='function.dat')
      read(777,*) ModDims23       ! 2: 2-D. 3: 3-D.
      read(777,*) unconfined      ! 1: unconfined. 0: confined.
      close(777)
      !ModDims23=2    ! 2: 2-D. 3: 3-D.
      !unconfined=0   ! 1: unconfined. 0: confined.
      mmoc=0
      iflag = 1   ! iflag =1 use mmoc, iflag=0 use finite element to solve the advection problem. 
      if(ModDims23==3) iflag = 1 ! 3-D only has mmoc
      
      if(myrank==0) then
          if(ModDims23==2) then
              if(unconfined==0) 
     & WRITE (string,*) ModDims23,'-D ','confined ','model'
              if(unconfined==1) 
     & WRITE (string,*) ModDims23,'-D ','unconfined ','model'
          else
              WRITE (string,*) ModDims23,'-D model'
          endif
          CALL PRINTMESSAGE(trim(adjustl(string)))
          call PrintMessage_5(trim(adjustl(string)))
      endif
      
c-------check input parameter values
      InputCheckFlag=0
      if(myrank==0) then
          call check_input(InputCheckFlag,printmessage,ModDims23)
      endif
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call MPI_BCAST(InputCheckFlag,1,MPI_INTEGER,0,MPI_COMM_WORLD,ierr)
          ! Data type:
          ! integer MPI_INTEGER
          ! real MPI_REAL
          ! real*8 MPI_DOUBLE_PRECISION
          ! character MPI_CHARACTER
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(InputCheckFlag==1) return
      
c-------read problem definitions
      filprob = 'problem.dat'
      OPEN (12,FILE = filprob,STATUS = 'unknown')
      READ (12,1201) title
      IF(trim(adjustl(title(1)))=='END') return
      READ (12,*) mponly
      READ (12,*) nout
      if(myrank>0) nout=0
      READ (12,*) kprob     !code for problem type
      READ (12,*) kfltyp    !kfltyp: flow field type
      READ (12,*) ihead     !ihead =1:total head; ihead = 0:pressure head
      if(ModDims23==3) kfltyp=2 ! 3-D
      if(ModDims23==3) ihead=1  !3-D
      close(12)
      
      !add by jw, if horizental plane, total head = pressure head
      if(kfltyp<1) ihead=0
      if(ModDims23==2) mband = 9
      if(ModDims23==3) mband = 27		!!!! Used to define the dimensions of variable matrix.
      
c-------read functions
      open(777,file='function.dat')
      read(777,*)                 ! 2: 2-D. 3: 3-D.
      read(777,*)                 ! 1: unconfined. 0: confined.
      read(777,*) ForParaFlag     ! 0: nctimes parallel. 1: solver parallel.
      read(777,*) PertAdj         ! 0: Pert. 1: Adj.
      read(777,*)                 ! 0: obs off. 1: obs on.
      read(777,*) Covoption       ! 1: Reduced order by SVD. 2: Full matrix. 3: No update.
      close(777)
      !ForParaFlag=0  ! 0: nctimes parallel. 1: solver parallel.
      if(mponly==0) ForParaFlag=0
      if(Covoption==2) PertAdj=1 ! When store fully Rffr, only adjoint is implemented.
      !PertAdj=1      ! 0: Pert. 1: Adj.
      !mmoc=0
      !iflag = 1   ! iflag =1 use mmoc, iflag=0 use finite element to solve the advection problem. 
      
      if(myrank==0) then
          if(mponly==0) then
              if(PertAdj==0) then
                  WRITE (string,*) 'Evaluate J by KLE pert.'
              else
                  WRITE (string,*) 'Evaluate J by adjoint'
              endif
              CALL PRINTMESSAGE(trim(adjustl(string)))
              call PrintMessage_5(trim(adjustl(string)))
              
              if(Covoption==1) then
                  WRITE (string,*) 'Reduced order by SVD.'
              elseif(Covoption==2) then
                  WRITE (string,*) 'Full matrix'
              elseif(Covoption==3) then
                  WRITE (string,*) 'No update'
              endif
              CALL PRINTMESSAGE(trim(adjustl(string)))
              call PrintMessage_5(trim(adjustl(string)))
          endif
      endif
	
      filgrid = 'grid.dat'
!--------read File name for material element info.
      filMatElement = 'grid-material.dat'
!--------read File name for non-linear iteration of solving Gm=d.
      filsim = 'simulation.dat'
!--------read File name for source/sink.
      filsource = 'sources.dat'
!--------read File name for transient time step info .     
      filtime = 'time.dat'
!--------read File name for material info.
      filnmat = 'material.dat'
!--------read File name for observation wells.
      filobwell = 'obwell.dat'
!--------read File name for Nodal x,y.
      filnxy = 'node.dat'
!--------read File name for Element Connection.
      filncn = 'element.dat'
!--------read File name for Boundary Elements.
      filnbndy = 'boundary.dat'
      filnbc = 'bc.dat'
!--------read File name for configuration printout.
      filout = 'O-output.dat'

!--------read File name for inverse.	
      if(mponly.ne.1) then
	    filsle    = 'sle.con' !sle.con: control flag
!--------read File name for prior info.
	    filprior  = 'prior.con'
!--------read File name for measurement state variables (head, flux......) data.
	    filehdata = 'InvObs.dat'
!--------read File name for measurement hydraulic property data.
	    filefdata = 'hard.dat'
	    
	    filfout   = 'O-kout.dat'
	    !filxxxx = 'kyout.dat'
          !filxxxx = 'nout.dat'
          filsout   = 'O-sout.dat'
          !filxxxx = 'axout.dat'
          !filxxxx = 'bxout.dat'
          !filxxxx = 'ayout.dat'
          !filxxxx = 'byout.dat'
          !filxxxx = 'amout.dat'
          !filxxxx = 'bmout.dat'
          !filxxxx = 'thetasout.dat'
          !filxxxx = 'thetarout.dat'
          !filxxxx = 'Dlout.dat'
          !filxxxx = 'Dtout.dat'
          !filxxxx = 'Dmout.dat'
          !filxxxx = 'rhobout.dat'
          filhout   = 'O-hout.dat'
	endif


!--   open files ----
      !OPEN (1,FILE = 'rstart.dat',STATUS = 'UNKNOWN')
      OPEN (17,FILE = filgrid,STATUS = 'UNKNOWN')
      OPEN (13,FILE = filnxy,STATUS = 'unknown')
      OPEN (18,FILE = filsim,STATUS = 'unknown')
      OPEN (14,FILE = filncn,STATUS = 'unknown')
      OPEN (15,FILE = filnmat,STATUS = 'unknown')
      OPEN (16,FILE = filnbndy,STATUS = 'unknown')
      open (22,file=filnbc,status='unknown')
      OPEN (19,FILE = filsource,STATUS = 'unknown') !modified for GUI 8/12/02
      if(kprob.ne.1) OPEN (20,FILE = filtime,STATUS = 'unknown')   !modified for GUI 10/23/02
      OPEN (21,FILE = filobwell,STATUS = 'unknown') !modified for GUI 10/23/02
      
      if(myrank==0) then
	    IF ( nout==1 ) OPEN (11,FILE = filout,STATUS = 'UNKNOWN')
      endif
      
c
c-------read problem definitions
c
      READ (17,*) nelem
      READ (17,*) nnode
      close(17)
      
      READ (18,*) itschm   !ietration scheme:1 for Picard iteration scheme; 2 for Newton-Raphson iteration scheme
      READ (18,*) lump !Indicates which scheme is used for storage terms
          !2  for Diagonal lumping, as in Finite Diff.
          !1  for Lumped Scheme
          !0  for Consistent Scheme
      READ (18,*) nvar !Indicates the variation of conductivity and moisture capacity within an element for the 
          !integration of element matrices; 0  for constant (equal to average of nodes, 1  for linear variation.
      READ (18,*) itermx !The maximum number of non-linear iterations.
      READ (18,*) xif !Time weighting factor for the flow equation (implicit, explicit, or Crank¡VNicolson)
      READ (18,*) xic !Time weighting factor for transport equation
      READ (18,*) tol !Tolerance for pressure head Convergence (L)
      READ (18,*) epsf !Convergence limit for Flow equation solver
      READ (18,*) epsv !Convergence limit for velocity equation solver
      READ (18,*) epsc !Convergence limit for transport equation solver
      close(18)
C-------parameter values for numerical solution schemes (implicit, explicit, or crack-nikson)
      IF ( xif<0.5 .OR. kprob==1 .OR. kprob==3 ) xif = 1 !(implicit)
      
      
      mxprnt = 100000

      READ (15,*) nmat  ! Number of different materials.
      READ (16,*) nbndry ! Number of nodes on the boundary.
      
!---------Determine the maximum number of the source/sink within single pumping events.
      READ (19,*) nctimes     ! No. of pumping event (stress).
      if(allocated(nsourc)) deallocate (nsourc)
      if(nctimes<=0) then
          allocate (nsourc(1))
      else
          allocate (nsourc(nctimes))
      endif
      READ (19,*) pulse
      max_nsourc = 0
      do i=1,nctimes
        READ (19,*) nsourc(i)    ! No. of sources and sinks.
        if(nsourc(i) > max_nsourc) max_nsourc = nsourc(i)
        do j=1,nsourc(i)
            read (19,*)
        enddo
      enddo
      rewind(19)
!-----read source/sink info      
      READ (19,*) nctimes
      if(nctimes<=0) nctimes=1
c---------check if source/sink is needed
      ids = 1     ! flag for source and sink.
      IF ( max_nsourc<=0 .or. nctimes<=0) THEN
        max_nsourc = 1
        ids = 0
        close(19)
      ENDIF
      
!---------Determine the maximum amount of the obv wells within all of the pumping events.
      ! If obwell at stress 1 = 1, 2, 3
      !    obwell at stress 2 = 1, 3, 5
      ! nObvWellTecplot = 4
      max_nhead = 0
      nObvWellTecplot = 0
      do i=1,nctimes
        read (21,*) temp,nhead
        do j=1,nhead
            nObvWellTecplot = nObvWellTecplot + 1
            read (21,*) ObvWellTecplot(nObvWellTecplot),
     & ObvWellNameTecplot(nObvWellTecplot)
            do k=2,nObvWellTecplot
                if(ObvWellTecplot(nObvWellTecplot)
     &                              ==ObvWellTecplot(k-1)) then
                    nObvWellTecplot = nObvWellTecplot - 1
                    exit
                endif
            enddo
        enddo
        if(nhead > max_nhead) max_nhead = nhead
      enddo
      if(myrank==0) then
          if(max_nhead>0 .and. mponly==1) open(54,file='O-FwdObs.dat')
      endif
      nhead = max_nhead
      nbtc = max_nhead
      if(nObvWellTecplot > 0) then
        idhead = 1
      else
        idhead = 0
      endif
      rewind(21)
      
      
!-----Read time data from time.dat
!-----Read time info-----
      if(allocated(tomoDT)) deallocate (tomoDT)
      if(allocated(tomoDTmax)) deallocate (tomoDTmax)
      if(allocated(tomodtmul)) deallocate (tomodtmul)
      if(allocated(TomoTMAX)) deallocate (TomoTMAX)
      if(allocated(tomomaxred)) deallocate (tomomaxred)
      if(allocated(tomotimkod)) deallocate (tomotimkod)
      allocate(tomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomomaxred(nctimes),tomotimkod(nctimes))
      ! yuli 2017.06.12
      
	if (KPROB.ne.1) then !kprob = 1 denotes steady flow
	  ! Read time step info
          ! Multiple time steps start
		!call TimeData1(DT, DTMAX ,DTMUL, TMAX,TIMKOD,MAXRED)
		call TimeData2(tomoDT,tomoDTMAX,tomoDTMUL,tomoTMAX,tomoTIMKOD,
     & tomoMAXRED,nctimes)
          
          ! Calculate nts
          tmp=0 ! Max nts
          do kct=1,nctimes
              dt=tomoDT(kct)
              dtmul=tomoDTMUL(kct)
              dtmax=tomoDTMAX(kct)
              tmax=tomoTMAX(kct)
              
              time_all=0
              nts=0
              do while(time_all<=tmax)
                  time_all=time_all+dt
                  nts=nts+1
                  
                  dt=dt*dtmul
                  if(dt>dtmax) dt=dtmax
              enddo
              
              if(nts>tmp) tmp=nts
          enddo
          nts=tmp
          
          ! For dt reduction
          found=.false.
          
          ! Unconfined
          if(Kfltyp==0 .and. unconfined==1) found=.true.
          
          !! IC and BC < 0
          !do i=1,nnode
          !    if(kfltyp/=0) then
          !        head=pmsic(i)+y(i)
          !    else
          !        head=pmsic(i)
          !    endif
          !    if(head<0) then
          !        found=.true.
          !        exit
          !    endif
          !enddo
          
          ! Variable saturated flow
          ! Fully saturated flow
          
          if(found) then
              ! Parameter and state variable relationship is nonlinear
              nts=nts*4
          else
              ! Parameter and state variable relationship is linear
              nts=nts*1.25
              nts=nts*10 !!!
          endif
          
          ! For obs time adjustment.
          ! maxnhwdaet
          nts=nts+100
          
          ! Calculate nts_inv
          nts_inv=nts
          
          !nts=0
          !do kct=1,nctimes
          !    TMAX=tomoTMAX(kct)
          !    DT=tomoDT(kct)
          !    tmp=nint(tmax/dt)
          !    if(tmp>nts) nts=tmp
          !enddo
          !nts=nts+100
          !nts_inv=nts
		!nts=nint(tmax/dt)+100     ! For fully saturated flow
          !nts=nint(tmax/dt)+100000 ! For variable saturated flow
          
          !what dose +10000 mean? something wrong?
		! nts: Number of time step
		! nts_inv: Number of time step for adjoint state variable calculation.
		! +10000 means we could have total amount of extra 10000 time steps. Yu-Li 2015.11.16
		! dt may become smaller if there's reduction of dt; therefore, need extra nts.
		!if(tmax-nts*dt>1e-10) then
		!    nts=nts+1
          !endif
          !nts_inv=nint(tmax/dt)+100
          ! Multiple time steps end
	else
		tomoDT(:)=1
          tomoTMAX(:)=1
		tomoTIMKOD(:)=0
		nts=2
          nts_inv=nts+1
	endif
      if(mponly==1) then
          numt=nts
          nts=0
          nts_inv=0
      endif
      if(allocated(fortime)) deallocate (fortime)
      if(allocated(inversetime)) deallocate (inversetime)
      allocate (fortime(nts),inversetime(nts_inv))	
	
!===== Define the dimenssions of variable matrix
      nconc = 1   ! node amount for solute transport calculation.
      IF ( kprob>2 .and. kprob<5 ) nconc = nnode ! If including solute transport.
      if(allocated(cms)) deallocate (cms)
      if(allocated(cmsic)) deallocate (cmsic)
      allocate (cms(nnode,nts_inv),cmsic(nnode))
	
      ! Parameters and variables for solving AX=B
	!m2 = 1 + mband*nnode  ! A=A
      !m3 = m2 + nnode       ! B=B
      !m4 = m3 + nnode       ! Bq=Bq
      !m5 = m4 + mband*nnode ! Decomp=Decomp
      !m6 = m5 + nnode       ! Pvec=Pvec
      !m7 = m6 + nnode       ! Qvec=Qvec
      !m8 = m7 + nnode       ! Rvec=Rvec
      !m9 = m8 + nnode       ! Svec=Svec
      !m10 = m9 + nnode - 1  ! Xvec=Xvec
      if(allocated(A)) deallocate (A)
      if(allocated(B)) deallocate (B)
      if(allocated(Bq)) deallocate (Bq)
      if(allocated(Decomp)) deallocate (Decomp)
      if(allocated(Pvec)) deallocate (Pvec)
      if(allocated(Qvec)) deallocate (Qvec)
      if(allocated(Rvec)) deallocate (Rvec)
      if(allocated(Svec)) deallocate (Svec)
      if(allocated(Xvec)) deallocate (Xvec)
      allocate (A(nnode,mband),B(nnode),Bq(nnode),Decomp(nnode,mband),
     & Pvec(nnode),Qvec(nnode),Rvec(nnode),Svec(nnode),Xvec(nnode))
      
      ! 
      !n2 = 1 + nnode    ! Angnrm=Angnrm
      !n3 = n2 + nelem   ! Cang=Cang
      !n4 = n3 + nconc   ! Conc=Conc
      !n5 = n4 + nconc   ! Concp=Concp
      !n6 = n5 + nconc   ! Concpn=Concpn
      !n7 = n6 + nconc   ! Cs=Cs
      !n8 = n7 + mxprnt  ! Outtim=Outtim   ! Time need to be output. 
      !n9 = n8 + nnode   ! p=p
      !n10 = n9 + nnode  ! ppp=Ppp
      !n11 = n10 + nnode ! p1=p1
      !n12 = n11 + nnode ! Q=Q       ! Save initial flux of the inside node (will not change during the iteration)
	!                                     ! and influx at the boundary.
      !n13 = n12 + max_nsourc ! Qsourc=Qsourc
      !n14 = n13 + nnode ! Q1=Q1      ! Fluxx at node at the last time step.
      !n15 = n14 + nnode ! Q2=Q2      ! Fluxy at node at the last time step.
      !n16 = n15 + nelem ! Sang=Sang
      !n17 = n16 + nconc ! Solflx=Solflx
      !n18 = n17 + nelem ! Te=Te      ! Moisture at element center at the last time step.
      !n19 = n18 + nnode ! Tn=Tn      ! Moisture at node at the last time step.
      !n20 = n19 + nnode ! x=x       ! node x
      !n21 = n20 + nnode ! y=y       ! node y
	!n22=  n21 + nconc ! sng(n21)=
	!n32=  n22 + max_nsourc ! Csourc=Csourc    !the n22 just jump to n32 !JSC,
      !
	!!n33=n32+nnode*nts ! pms=pms    ! Pressure head at each time step.
      !n33=n32+nnode*nts_inv ! pms=pms    ! Pressure head at each time step.
      !n34=n33+nnode-1   ! pmsic=pmsic   ! Initial pms. Stores ic and bc.
      if(allocated(Angnrm)) deallocate (Angnrm)
      if(allocated(Cang)) deallocate (Cang)
      if(allocated(Conc)) deallocate (Conc)
      if(allocated(Concp)) deallocate (Concp)
      if(allocated(Concpn)) deallocate (Concpn)
      if(allocated(Cs)) deallocate (Cs)
      if(allocated(Outtim)) deallocate (Outtim)
      if(allocated(p)) deallocate (p)
      if(allocated(ppp)) deallocate (ppp)
      if(allocated(p1)) deallocate (p1)
      if(allocated(Q)) deallocate (Q)
      if(allocated(Qsourc)) deallocate (Qsourc)
      if(allocated(Q1)) deallocate (Q1)
      if(allocated(Q2)) deallocate (Q2)
      if(allocated(Q3)) deallocate (Q3)
      if(allocated(Sang)) deallocate (Sang)
      if(allocated(Solflx)) deallocate (Solflx)
      if(allocated(Te)) deallocate (Te)
      if(allocated(Tn)) deallocate (Tn)
      if(allocated(x)) deallocate (x)
      if(allocated(y)) deallocate (y)
      if(allocated(Csourc)) deallocate (Csourc)
      if(allocated(pms)) deallocate (pms)
      if(allocated(pmsic)) deallocate (pmsic)
      allocate (Angnrm(nnode),Cang(nelem),Conc(nconc),Concp(nconc),
     & Concpn(nconc),Cs(nconc),Outtim(mxprnt),p(nnode),ppp(nnode),
     & p1(nnode),Q(nnode),Qsourc(max_nsourc),Q1(nnode),Q2(nnode),
     & Q3(nnode),
     & Sang(nelem),Solflx(nconc),Te(nelem),Tn(nnode),x(nnode),
     & y(nnode),Csourc(max_nsourc),pms(nnode,nts_inv),pmsic(nnode))
      
      !
      !i2 = 1 + nnode        ! Kode=Kode
      !i3 = i2 + nconc       ! Kodec=Kodec
      !i4 = i3 + nnode       ! Locate=Locate
      !i5 = i4 + mband*nnode ! Nconct=Nconct
      !i6 = i5 + nnode       ! Ndiag=Ndiag
      !i7 = i6 + max_nsourc  ! Nelsrc=Nelsrc
      !i8 = i7 + nbndry      ! Nodb=Nodb
C-----array dimension for concentration breakthrough
      !i9 = i8 + nbtc        ! Nodbtc=Nodbtc
C-----array dimension for hydrography
      !i10 = i9 + nhead      ! Nodhead=Nodhead
      !i11 = i10 + 64*nnode  ! Nodel=Nodel
      !i12 = i11 + nelem*9   ! nodmat=nodmat(nelem,9)
      !i13 = i12 + nnode - 1 ! Ntotal=Ntotal
      if(allocated(Kode)) deallocate (Kode)
      if(allocated(Kodec)) deallocate (Kodec)
      if(allocated(Locate)) deallocate (Locate)
      if(allocated(Nconct)) deallocate (Nconct)
      if(allocated(Ndiag)) deallocate (Ndiag)
      if(allocated(Nelsrc)) deallocate (Nelsrc)
      if(allocated(Nodb)) deallocate (Nodb)
      if(allocated(Nodbtc)) deallocate (Nodbtc)
      if(allocated(Nodhead)) deallocate (Nodhead)
      if(allocated(Nodel)) deallocate (Nodel)
      if(allocated(nodmat)) deallocate (nodmat)
      if(allocated(Ntotal)) deallocate (Ntotal)
      allocate (Kode(nnode),Kodec(nconc),Locate(nnode),
     & Nconct(nnode,mband),Ndiag(nnode),Nelsrc(max_nsourc),
     & Nodb(nbndry),Nodbtc(nbtc),Nodhead(nhead),Nodel(nnode,64),
     & nodmat(nelem,9),Ntotal(nnode))
      
      !IF ( nout==1 ) WRITE (11,1101) m10 , n34 , i13     !JSC, n21 changed to n34
      !if(allocated(dbl)) deallocate (dbl)
      !if(allocated(sng)) deallocate (sng)   !JSC,  if(allocated(sngl)) deallocate (sngl)!JX,
      !if(allocated(intg)) deallocate (intg)
      if(allocated(SATK)) deallocate (SATK)
      if(allocated(SS)) deallocate (SS)
      if(allocated(POR)) deallocate (POR)
      if(allocated(ALPHAK)) deallocate (ALPHAK)
      if(allocated(BETAK)) deallocate (BETAK)
      if(allocated(ALPHAT)) deallocate (ALPHAT)
      if(allocated(BETAT)) deallocate (BETAT)
      if(allocated(WCS)) deallocate (WCS)
      if(allocated(WCR)) deallocate (WCR)
      if(allocated(IDM)) deallocate (IDM)
      if(allocated(DLONG)) deallocate (DLONG)
      if(allocated(DTR)) deallocate (DTR)
      if(allocated(DMOL)) deallocate (DMOL)
      if(allocated(BULKD)) deallocate (BULKD)
      !allocate (dbl(m10) , sng(n34) , intg(i13))   !JSC, !sng(n34) changed to sngl(n23)
	allocate (SS(nelem),POR(nelem),
     &           ALPHAT(nelem),BETAT(nelem),WCS(nelem),
     &           WCR(nelem),IDM(nelem),DLONG(nelem),DTR(nelem),
     &           DMOL(nelem),BULKD(nelem) ) ! Change nmat to nelem. ! Yu-Li 2016.01.11 Separate material and computational grid.
      
      if(ModDims23==2) allocate(SATK(2,nelem),ALPHAK(2,nelem),
     & BETAK(2,nelem))
      if(ModDims23==3) allocate(SATK(3,nelem),ALPHAK(3,nelem),
     & BETAK(3,nelem))
      
      ! DNAPL
      if(allocated(SatDnapl)) deallocate (SatDnapl)
      allocate(SatDnapl(nelem))
      
	! Yu-Li 2016.01.11 Separate material and computational grid start.
      if(allocated(SATK_MatGrid)) deallocate (SATK_MatGrid)
      if(allocated(SS_MatGrid)) deallocate (SS_MatGrid)
      if(allocated(POR_MatGrid)) deallocate (POR_MatGrid)
      if(allocated(ALPHAK_MatGrid)) deallocate (ALPHAK_MatGrid)
      if(allocated(BETAK_MatGrid)) deallocate (BETAK_MatGrid)
      if(allocated(ALPHAT_MatGrid)) deallocate (ALPHAT_MatGrid)
      if(allocated(BETAT_MatGrid)) deallocate (BETAT_MatGrid)
      if(allocated(WCS_MatGrid)) deallocate (WCS_MatGrid)
      if(allocated(WCR_MatGrid)) deallocate (WCR_MatGrid)
      if(allocated(IDM_MatGrid)) deallocate (IDM_MatGrid)
      if(allocated(DLONG_MatGrid)) deallocate (DLONG_MatGrid)
      if(allocated(DTR_MatGrid)) deallocate (DTR_MatGrid)
      if(allocated(DMOL_MatGrid)) deallocate (DMOL_MatGrid)
      if(allocated(BULKD_MatGrid)) deallocate (BULKD_MatGrid)
      allocate(SS_MatGrid(nmat),POR_MatGrid(nmat),
     & ALPHAT_MatGrid(nmat),BETAT_MatGrid(nmat),WCS_MatGrid(nmat),
     & WCR_MatGrid(nmat),IDM_MatGrid(nmat),DLONG_MatGrid(nmat),
     & DTR_MatGrid(nmat),DMOL_MatGrid(nmat),BULKD_MatGrid(nmat))
      
      if(ModDims23==2) allocate(SATK_MatGrid(2,nmat),
     & ALPHAK_MatGrid(2,nmat),BETAK_MatGrid(2,nmat))
      if(ModDims23==3) allocate(SATK_MatGrid(3,nmat),
     & ALPHAK_MatGrid(3,nmat),BETAK_MatGrid(3,nmat))
      ! Yu-Li 2016.01.11 Separate material and computational grid end.
	if(allocated(observationame)) deallocate (observationame)
      allocate(observationame(nhead)) !JX, for oberservation name
      if(allocated(simtim)) deallocate (simtim)
      allocate (simtim(mxprnt))
      
!-----read coordinate, initial condition, and boundary boundary info
      if(allocated(q_seepage_bc)) deallocate (q_seepage_bc)
      allocate (q_seepage_bc(nnode))	! Seepage face bc 2015.10.09
      if(allocated(z)) deallocate (z)
      allocate (z(nnode))
      CALL NODDAT(Angnrm,Concp,Ihead,Kfltyp,Kode,Kodec,Nbndry,
     & Nconc,Nnode,Nodb,Nout,p,p1,Q,Solflx,
     & x,y,z,pmsic,printmessage,q_seepage_bc,cmsic,ModDims23)    !JSC, sng changed to sngl and delete pmsic
      close(13)
      close(22)
      
      ! Reset kode
      if(allocated(kode_backup)) deallocate (kode_backup)
      if(allocated(kodec_backup)) deallocate (kodec_backup)
      allocate(kode_backup(nnode),kodec_backup(nnode))
      do i=1,nnode
          kode_backup(i)=kode(i) ! Type of flow boundary condition
      enddo
      if(kprob>=3) kodec_backup(:)=kodec(:)
          
!-----read element data 
      if(allocated(NodMatMat)) deallocate (NodMatMat)
      allocate(NodMatMat(nmat,9))
      if(allocated(cc)) deallocate (cc)
      allocate(cc(nelem,3,3))
	CALL ELMDAT(Cang,Nelem,nodmat,Nout,Sang,NodMatMat,nmat,cc,ModDims23)   !JSC,  sng need changed to sngl
      close(14)
      
!-----Build the relationship between nodes and element on the material grid
      if(ModDims23==2) call BulidNodMatMat(nmat,NodMatMat,nelem,
     &nodmat,x,y,Nnode)
      if(ModDims23==3) call BulidNodMatMat_3D(nmat,NodMatMat,nelem,
     &nodmat,x,y,Nnode,z)
      
!-----read material data
	if(ModDims23==2) call MATDAT(KPROB,NMAT,NOUT,nodmat,nelem)
	if(ModDims23==3) call MATDAT_3D(KPROB,NMAT,NOUT,nodmat,nelem)
        
        if(allocated(initk)) deallocate (initk)
        if(allocated(initss)) deallocate (initss)
        if(allocated(inita)) deallocate (inita)
        if(allocated(initn)) deallocate (initn)
        if(allocated(initts)) deallocate (initts)
        if(allocated(inittr)) deallocate (inittr)
        if(allocated(initRffr_dia)) deallocate (initRffr_dia)
        if(allocated(initRssr_dia)) deallocate (initRssr_dia)
        if(allocated(initRaar_dia)) deallocate (initRaar_dia)
        if(allocated(initRnnr_dia)) deallocate (initRnnr_dia)
        if(allocated(initRtstsr_dia)) deallocate (initRtstsr_dia)
        if(allocated(initRtrtrr_dia)) deallocate (initRtrtrr_dia)
        
	  if(allocated(lhdata)) deallocate (lhdata)
	  if(allocated(nhwdaet)) deallocate (nhwdaet)
	  if(allocated(hdata)) deallocate (hdata)
	  if(allocated(ctimes)) deallocate (ctimes)
	  if(allocated(porw)) deallocate (porw)
	  if(allocated(backhdatait)) deallocate (backhdatait)
	  if(allocated(timeHdata)) deallocate (timeHdata)
	  if(allocated(hdatait)) deallocate (hdatait)
        
        ! Flux and moisture
        if(allocated(Q1ms)) deallocate (Q1ms) ! Fluxx at each observed time.
        if(allocated(Q2ms)) deallocate (Q2ms) ! Fluxy at each observed time.
        if(allocated(Q3ms)) deallocate (Q3ms) ! Fluxz at each observed time.
        if(allocated(tnms)) deallocate (tnms) ! Moisture at each observed time.
        
        ! Parallel forward
        if(allocated(pms_all)) deallocate (pms_all)
        if(allocated(Q1ms_all)) deallocate (Q1ms_all)
        if(allocated(Q2ms_all)) deallocate (Q2ms_all)
        if(allocated(Q3ms_all)) deallocate (Q3ms_all)
        if(allocated(tnms_all)) deallocate (tnms_all)
        if(allocated(fortime_all)) deallocate (fortime_all)
        if(allocated(nfor_all)) deallocate (nfor_all)
        if(allocated(kode_all)) deallocate (kode_all)
        if(allocated(pmsic_all)) deallocate (pmsic_all)
        if(allocated(cms_all)) deallocate (cms_all)
        if(allocated(kodec_all)) deallocate (kodec_all)
        if(allocated(cmsic_all)) deallocate (cmsic_all)
        
        ! ! Multiple time steps
        if(allocated(tomoOuttim)) deallocate (tomoOuttim)
        if(allocated(tomoSimtim)) deallocate (tomoSimtim)
        if(allocated(tomonumtim)) deallocate (tomonumtim)
        allocate(tomoSimtim(Mxprnt,nctimes),tomoOuttim(Mxprnt,nctimes),
     & tomonumtim(nctimes))
      ! Not sure wheteher numtim need to be changed for each stress or not? yuli 2017.06.12
      
!-----! ERT
      open(55,file='ERTDipole.dat')
      read(55,*) tmp,ERTflag
      close(55)
      if(ERTflag/=0) ERTflag=1
      
      
!-----read computation element
      ! Yu-Li modified. 2023.10.05
      ! Computation element center coordinate.
      ! Solute transport
      if(kprob==3 .or. kprob==4) then
      
      ! Variables Format
      ! CompElemCenter(Nelem,1:3)
      ! #  x   y
      ! 1 0.5 0.5
      ! 2 1.5 0.5
      ! 3 0.5 1.5
      ! 4 1.5 1.5
      ! ...
      ! ...
      !
      if(allocated(CompElemCenter)) deallocate (CompElemCenter)
      allocate(CompElemCenter(Nelem,4))
      
      ! Calculate CompElemCenter
      if(ModDims23==2) call MatCenter0(CompElemCenter,nelem,nodmat,
     & x,y,z,nnode,nprocs,myrank,0)
      if(ModDims23==3) call MatCenter_3D(CompElemCenter,nelem,nodmat,
     & x,y,z,nnode,nprocs,myrank,0)
      
      ! Store CompElemCenter into a 2-D or 3-D array. Link MatCenter to element number
      ! Define nx, ny, nz
      ! Find number of element in xyz directions
      if(allocated(CompElemCenterValue)) 
     & deallocate (CompElemCenterValue)
      allocate(CompElemCenterValue(Nelem,3))
      do k=1,ModDims23
          nCompElemCenterValue=0
          do i=1,nelem
              found=.true.
              do j=1,nCompElemCenterValue
                if(CompElemCenter(i,k+1)==CompElemCenterValue(j,k)) then
                      found=.false.
                      exit
                  endif
              enddo
              ! if find a new CompMatCenterValue
              if(found==.true.) then
                  nCompElemCenterValue=nCompElemCenterValue+1
      CompElemCenterValue(nCompElemCenterValue,k)=CompElemCenter(i,k+1)
              endif
          enddo
          if(k==1) nx=nCompElemCenterValue
          if(k==2) ny=nCompElemCenterValue
          if(k==3) nz=nCompElemCenterValue
      enddo
      if(ModDims23==2) then
          nz=1
          CompElemCenterValue(:,3)=0
      endif
      
      ! CompElemCenter2 stores element number
      ! CompElemCenter2(2,1,3) means the element number of 2nd grid in x direction, 1st grid in y direction, and 3rd grid in z direction
      if(allocated(CompElemCenter2)) deallocate (CompElemCenter2)
      allocate(CompElemCenter2(nx,ny,nz))
      do m=1,nelem
      do i=1,nx
          if(CompElemCenter(m,2)==CompElemCenterValue(i,1)) then
          do j=1,ny
              if(CompElemCenter(m,3)==CompElemCenterValue(j,2)) then
              if(ModDims23==2) then
                  CompElemCenter2(i,j,1)=m
              else
                  do k=1,nz
                      if(CompElemCenter(m,4)==CompElemCenterValue(k,3)) 
     &                    CompElemCenter2(i,j,k)=m
                  enddo
              endif
              endif
          enddo
          endif
      enddo
      enddo
      
      endif
      
      
      if(mponly.ne.1) then	! If run inverse problem
!-----read material element
      ! Material element center coordinate.
	! will be used to form the covariance matrix of the element hydraulic properties.
      ! Yu-Li 2016.01.11 Separate material and computational grid start.
      if(myrank==0) open(23,FILE = filMatElement)
      
      ! Variables Format
      ! MatCenter(Nmat,1:3)
      ! #  x   y
      ! 1 0.5 0.5
      ! 2 1.5 0.5
      ! 3 0.5 1.5
      ! 4 1.5 1.5
      ! ...
      ! ...
      !
      if(allocated(MatCenter)) deallocate (MatCenter)
      allocate(MatCenter(Nmat,4))
    !  do i=1,Nmat
    !    read(23,*) MatCenter(i,1),MatCenter(i,2),MatCenter(i,3),
    ! & MatCenter(i,4)
    !  enddo
      
      ! Calculate MatCenter
      if(ModDims23==2) call MatCenter0(MatCenter,nmat,nodmatmat,
     & x,y,z,nnode,nprocs,myrank,1)
      if(ModDims23==3) call MatCenter_3D(MatCenter,nmat,nodmatmat,
     & x,y,z,nnode,nprocs,myrank,1)
      ! Yu-Li 2016.01.11 Separate material and computational grid end.
      
!----control foward-inverse simulation, parameters to all kinds of iteration  
	call InputProgControl(mreadh,mponly,linearpert,jonly,mconly,
     +           nosample,nsolver,iout,iter,lastiter,tolv,tolh,
     +	       ItLoop, MaxLoop,comloop,filsle,ferr,herr,werr)

!----read inverse information file
      if(ModDims23==2) then
          call InputSecondaryInfo(filprior,
     &    fflag,cx,cy,var,model,
     *    sflag,cxs,cys,vars,models,
     *    aflag,cxa,cya,vara,modela,
     &    nflag,cxn,cyn,varn,modeln,
     *    tsflag,cxts,cyts,varts,modelts,
     &    trflag,cxtr,cytr,vartr,modeltr,
     &    nmat,HomoFlag,nzone)
          if(fflag==1) cz=1
          if(sflag==1) czs=1
          if(aflag==1) cza=1
          if(nflag==1) czn=1
          if(tsflag==1) czts=1
          if(trflag==1) cztr=1
      endif
      if(ModDims23==3) call InputSecondaryInfo_3D(filprior,
     &    fflag,cx,cy,cz,var,model,
     *    sflag,cxs,cys,czs,vars,models,
     *    aflag,cxa,cya,cza,vara,modela,
     &    nflag,cxn,cyn,czn,varn,modeln,
     *    tsflag,cxts,cyts,czts,varts,modelts,
     &    trflag,cxtr,cytr,cztr,vartr,modeltr,
     &    nmat,HomoFlag,nzone)
      
!-----! Input hard data
	Call InputHardData(fileFdata,nnode,
     & Nmat,NodMatMat,x,y,z,ModDims23,
     & fflag,nfdata,lfdata,fdata,
     & sflag,nsdata,lsdata,sdata,
     & aflag,nadata,ladata,adata,
     & nflag,nndata,lndata,vndata,
     & tsflag,ntsdata,ltsdata,tsdata,
     & trflag,ntrdata,ltrdata,trdata)
      
      ! fft compression
      fftFlag=0
      ncompfft=0
          
      ! Effective field (assume to be homogeneous)
      oldnmat=nmat ! oldnmat is the total number of material grid.
                   ! It is utilized to printout estimated field.
      if(HomoFlag==1) then
          nmat=nzone
          
          !nodmat(:,5)=1
          if(ModDims23==2) then
              do i=1,nelem
                  j=nodmat(i,5)
                  k=kode(j)
                  kode(j)=nodmatmat(k,5)
              enddo
          else
              do i=1,nelem
                  !j=i11+nelem*8+i-1
                  j=nodmat(i,9)
                  k=kode(j)
                  kode(j)=nodmatmat(k,9)
              enddo
          endif
          ! Currently,
          ! in homo case,
          ! the update of parameters (K, Ss, a, n, ts, tr) are:
          ! Ss(1:oldnmat) will be updated.
          ! Ss_matgrid(1) will be updated.
          ! Ss_matgrid(2:oldnmat) won't be updated.
      endif
      
	! Backup initial unconditional mean material of each element.
	  allocate(initk(nmat))
	  allocate(initss(nmat))
	  allocate(inita(nmat))
	  allocate(initn(nmat))
	  allocate(initts(nmat))
	  allocate(inittr(nmat))
	  allocate(initRffr_dia(nmat))
	  allocate(initRssr_dia(nmat))
	  allocate(initRaar_dia(nmat))
	  allocate(initRnnr_dia(nmat))
	  allocate(initRtstsr_dia(nmat))
	  allocate(initRtrtrr_dia(nmat))
        
        if(fflag==1) then
          do i=1,nmat
            initk(i)=SATK_MatGrid(1,i) !Set initial K
          enddo
        endif
        if(sflag==1) initss(:)=SS_MatGrid(:)
        if(aflag==1) then
          do i=1,nmat
            inita(i)=ALPHAK_MatGrid(1,i)
            ! If exp model
            if(idm_matgrid(i)==1) initn(i)=ALPHAT_MatGrid(i)
          enddo
        endif
        if(nflag==1) then
          do i=1,nmat
            if(idm_matgrid(i)/=1) initn(i)=BETAK_MatGrid(1,i)
          enddo
        endif
        if(tsflag==1) initts(:)=WCS_MatGrid(:)
        if(trflag==1) inittr(:)=WCR_MatGrid(:)
        if(trflag==1) inittr(:)=DLONG_MatGrid(:) !!@
      
	
	if(KPROB.eq.1 .or. KPROB.eq.3) then ! If saturated steady state flow, we cannot estimate Ss.
          if(sflag==1) then
              if(myrank==0) CALL PRINTMESSAGE( 
     &'If saturated steady state flow, we cannot estimate Ss.')
              !return
              sflag=0
          endif
    !      if(tsflag==1) then
    !          if(myrank==0) CALL PRINTMESSAGE( 
    ! &'If saturated steady state flow, we cannot estimate ts.')
    !          if(myrank==0) CALL PRINTMESSAGE(
    ! &'Because obs head is not sensitive with ts at late time.')
    !          return
    !      endif
          if(trflag==1) then
              if(myrank==0) CALL PRINTMESSAGE( 
     &'If saturated steady state flow, we cannot estimate tr.')
              if(myrank==0) CALL PRINTMESSAGE(
     &'Because obs head is not sensitive with tr at late time.')
              return
          endif
	endif
      
!-----read secondary data     
      ! maxnhwdata: Total number of obs data (head/water content/flux).
      call GetHDataNumber(maxnhwdata,filehdata,nctimes)
      
      if(allocated(tmp_hdata)) deallocate (tmp_hdata)
	allocate(lhdata(maxnhwdata),nhwdaet(nctimes),
     & tmp_hdata(maxnhwdata,2),timeHdata(maxnhwdata),
     & hdatait(maxnhwdata),porw(maxnhwdata),backhdatait(maxnhwdata))
      
	allocate(ctimes(nctimes))
	
      call InputSecondaryData(fileHdata,
     *	 lhdata,tmp_hdata,maxnhwdata,ctimes,nhwdaet,porw,nctimes,
     *   kfltyp,ihead,z,nnode,TimeHData,KPROB,tomotmax)
      
	allocate(hdata(maxnhwdata,2))
      do i=1,maxnhwdata
        hdata(i,1)=tmp_hdata(i,1)
        hdata(i,2)=tmp_hdata(i,2)
        
        !hdata(i,2)=log(abs(hdata(i,2))) ! log flux
      enddo
      if(allocated(tmp_hdata)) deallocate (tmp_hdata)
      
      ! ERT
      if(ERTflag==1) then
          if(allocated(dipole)) deallocate (dipole)
          allocate(dipole(maxnhwdata,2))
          
          open(55,file='ERTDipole.dat')
          i=0
	    do k=1,nctimes
              ! Read observed data
		    read(55,*) 
              do j=1,nhwdaet(k)
                  i=i+1
                  read(55,*) dipole(i,1),dipole(i,2)
              enddo
          enddo
          close(55)
      endif
      ! Change from total head to pressure head.
      if(ERTflag==1) then
      if(kfltyp/=0) then
        do i=1,maxnhwdata
          j=dipole(i,1)
          k=dipole(i,2)
          hdata(i,2)=hdata(i,2)-ihead*(z(j)-z(k))
	  enddo		
	endif
	endif
      
      ! Flux and moisture
      maxnhwdaet=maxval(nhwdaet(:))
      !maxnhwdaet=maxnhwdata
      allocate (Q1ms(nnode,maxnhwdaet),Q2ms(nnode,maxnhwdaet),
     & Q3ms(nnode,maxnhwdaet))
      allocate (tnms(nnode,maxnhwdaet))
      
      ! Parallel forward
      open(777,file='function.dat')
      read(777,*)                 ! 2: 2-D. 3: 3-D.
      read(777,*)                 ! 1: unconfined. 0: confined.
      read(777,*)                 ! 0: nctimes parallel. 1: solver parallel.
      read(777,*)                 ! 0: Pert. 1: Adj.
      read(777,*) rp,rq1,rq2,rq3,rq,rw,rc,rcq
      close(777)
      if(PertAdj==0) then
          allocate (pms_all(0,0,0),cms_all(0,0,0),
     & Q1ms_all(0,0,0),
     & Q2ms_all(0,0,0),
     & Q3ms_all(0,0,0),
     & tnms_all(0,0,0))
          allocate (fortime_all(0,0),nfor_all(0))
          allocate (kode_all(0,0),kodec_all(0,0))
          allocate (pmsic_all(0,0),cmsic_all(0,0))
      else
          !if(rp+rq1+rq2+rq3+rq+rc>0) then
              allocate (pms_all(nnode,nts_inv,nctimes))
          !else
          !    allocate (pms_all(0,0,0))
          !endif
          if(rq1+rq2+rq3+rq+rc>0) then
              allocate (Q1ms_all(nnode,maxnhwdaet,nctimes))
              allocate (Q2ms_all(nnode,maxnhwdaet,nctimes))
              allocate (Q3ms_all(nnode,maxnhwdaet,nctimes))
          else
              allocate (Q1ms_all(0,0,0))
              allocate (Q2ms_all(0,0,0))
              allocate (Q3ms_all(0,0,0))
          endif
          if(rc==1) then
              allocate (cms_all(nnode,nts_inv,nctimes))
          else
              allocate (cms_all(0,0,0))
          endif
          if(rc+rw>0) then
              allocate (tnms_all(nnode,maxnhwdaet,nctimes))
          else
              allocate (tnms_all(0,0,0))
          endif
          allocate (fortime_all(nts,nctimes),nfor_all(nctimes))
          allocate (kode_all(nnode,nctimes))
          allocate (pmsic_all(nnode,nctimes))
          allocate (kodec_all(nnode,nctimes))
          allocate (cmsic_all(nnode,nctimes))
      endif
      
      ! Variable for adjoint calculation
      if(allocated(noloc)) deallocate (noloc)
      if(allocated(notime)) deallocate (notime)
      if(allocated(nob)) deallocate (nob)
      if(allocated(notype)) deallocate (notype)
      allocate (noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499),notype(maxnhwdaet))
	!yu-li changes from 100 to current number. Should be larger than "numtim". 
	
      ! Multiple time steps start
      ! Force timkod = -1 when doing inverse problem.
      !timkod = -1
      tomotimkod(:) = -1
      ! Generate outtim(:) for inverse problem.
      !numtim=1
      tomonumtim(:)=1
      do kct=1,nctimes
          if (kct == 1)  then
		  ndb=1
		  nhwdata=nhwdaet(kct)
		  nde=nhwdaet(kct)
	    else
		  ndb=ndb+nhwdata
		  nhwdata=nhwdaet(kct)
		  nde=nde+nhwdata
          endif
          tomoouttim(1,kct)=timehdata(ndb)
	    do i=ndb+1,nde
              tmp=timehdata(i)
              numtim=tomonumtim(kct)
              Outtim(:)=tomoouttim(:,kct)
              call sorttime(tmp,Outtim,numtim,Mxprnt)
              tomonumtim(kct)=numtim
              tomoouttim(:,kct)=Outtim(:)
          enddo 
          tomoSimtim(:,kct)=tomoouttim(:,kct)
      enddo
	!Outtim=timehdata(1)
	!do i=2,maxnhwdata
      !    call sorttime(timehdata(i),Outtim,numtim,Mxprnt)
      !enddo       
      !do i=1,numtim
      !    Simtim(i)=sng(n7+i-1)
      !enddo
      ! Multiple time steps end
      
!---------Determine the maximum amount of the obv wells within all of the pumping events.
      ! Adjoint state variable. yu-li 2016.07.26 start
      ! If obwell at stress 1 = 1, 2, 3
      !    obwell at stress 2 = 1, 3, 5
      ! nObvWellAdj = 4
      
      ! Non-redundant obwell node number.
      ! If fully saturated flow, we don't need to do the adjoint again if the
      ! well locations are the same in the different stress.
      if(allocated(ObvWellAdj)) deallocate (ObvWellAdj)
	allocate(ObvWellAdj(2*maxnhwdata+1))
      if(allocated(ObvWellAdjporw)) deallocate (ObvWellAdjporw)
	allocate(ObvWellAdjporw(2*maxnhwdata+1))
      nObvWellAdj = 0
      do j=1,maxnhwdata
          nObvWellAdj = nObvWellAdj + 1
          ObvWellAdj(nObvWellAdj) = hdata(j,1) ! Obwell node number.
          ObvWellAdjporw(nObvWellAdj) = porw(j) ! Obwell measurement type.
          do k=2,nObvWellAdj
              if(ObvWellAdj(nObvWellAdj)==ObvWellAdj(k-1) .and. 
     &           ObvWellAdjporw(nObvWellAdj)==ObvWellAdjporw(k-1)) then
                  nObvWellAdj = nObvWellAdj - 1
                  exit
              endif
          enddo
      enddo
      if(ERTflag==1) then
      nObvWellAdj = 0
      do j=1,maxnhwdata
          nObvWellAdj = nObvWellAdj + 1
          ObvWellAdj(nObvWellAdj) = dipole(j,1) ! Obwell node number.
          ObvWellAdjporw(nObvWellAdj) = porw(j) ! Obwell measurement type.
          do k=2,nObvWellAdj
              if(ObvWellAdj(nObvWellAdj)==ObvWellAdj(k-1) .and. 
     &           ObvWellAdjporw(nObvWellAdj)==ObvWellAdjporw(k-1)) then
                  nObvWellAdj = nObvWellAdj - 1
                  exit
              endif
          enddo
      enddo
      do j=1,maxnhwdata
          nObvWellAdj = nObvWellAdj + 1
          ObvWellAdj(nObvWellAdj) = dipole(j,2) ! Obwell node number.
          ObvWellAdjporw(nObvWellAdj) = porw(j) ! Obwell measurement type.
          do k=2,nObvWellAdj
              if(ObvWellAdj(nObvWellAdj)==ObvWellAdj(k-1) .and. 
     &           ObvWellAdjporw(nObvWellAdj)==ObvWellAdjporw(k-1)) then
                  nObvWellAdj = nObvWellAdj - 1
                  exit
              endif
          enddo
      enddo
      endif
      
      ! Max obs time at the obwell.
      ! For fully saturated flow adjoint state variable calculation.
      if(allocated(ObvWellAdjTime)) deallocate (ObvWellAdjTime)
	allocate(ObvWellAdjTime(nObvWellAdj))
      
      if(ERTflag==0) then
      ObvWellAdjTime(:)=0
      do j=1,maxnhwdata
          do k=1,nObvWellAdj
              if(hdata(j,1)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) exit
          enddo
          !if(kprob/=1) then
            if(timehdata(j)>ObvWellAdjTime(k)) then
              ObvWellAdjTime(k) = timehdata(j)
            endif
          !endif
      enddo
      
      ! Non-redundant obwell time. Order from small to large.
      if(allocated(ObvWellAdjTimeAll)) deallocate (ObvWellAdjTimeAll)
	allocate(ObvWellAdjTimeAll(maxnhwdata,nObvWellAdj))
      
      ObvWellAdjTimeAll(:,:)=-1
      do k=1,nObvWellAdj
          i=0
          do j=1,maxnhwdata
              if(hdata(j,1)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) then
      call sorttime(timehdata(j),ObvWellAdjTimeAll(:,k),i,maxnhwdata)
              endif
          enddo
      enddo
      elseif(ERTflag==1) then
      ObvWellAdjTime(:)=0
      do j=1,maxnhwdata
          do k=1,nObvWellAdj
              if(dipole(j,1)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) exit
          enddo
          !if(kprob/=1) then
            if(timehdata(j)>ObvWellAdjTime(k)) then
              ObvWellAdjTime(k) = timehdata(j)
            endif
          !endif
      enddo
      do j=1,maxnhwdata
          do k=1,nObvWellAdj
              if(dipole(j,2)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) exit
          enddo
          !if(kprob/=1) then
            if(timehdata(j)>ObvWellAdjTime(k)) then
              ObvWellAdjTime(k) = timehdata(j)
            endif
          !endif
      enddo
      
      ! Non-redundant obwell time. Order from small to large.
      if(allocated(ObvWellAdjTimeAll)) deallocate (ObvWellAdjTimeAll)
	allocate(ObvWellAdjTimeAll(maxnhwdata,nObvWellAdj))
      
      ObvWellAdjTimeAll(:,:)=-1
      do k=1,nObvWellAdj
          i=0
          do j=1,maxnhwdata
              if(dipole(j,1)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) then
      call sorttime(timehdata(j),ObvWellAdjTimeAll(:,k),i,maxnhwdata)
              endif
          enddo
      enddo 
      do k=1,nObvWellAdj
          i=0
          do j=1,maxnhwdata
              if(dipole(j,2)==ObvWellAdj(k) .and.
     &           porw(j)==ObvWellAdjporw(k)) then
      call sorttime(timehdata(j),ObvWellAdjTimeAll(:,k),i,maxnhwdata)
              endif
          enddo
      enddo 
      endif
      
      if(allocated(adj_f_AllObvwell)) deallocate (adj_f_AllObvwell)
      if(allocated(la_AllObvwell)) deallocate (la_AllObvwell)
      if(allocated(inversetime_AllObvwell)) 
     & deallocate (inversetime_AllObvwell)
      if(PertAdj==0) then
          allocate(adj_f_AllObvwell(0,0,0))
	    allocate(la_AllObvwell(0))
          allocate(inversetime_AllObvwell(0,0))
      else
          allocate(adj_f_AllObvwell(nnode,(nts_inv+2),nObvWellAdj))
          allocate(la_AllObvwell(nObvWellAdj))
          allocate(inversetime_AllObvwell(nts_inv+2,nObvWellAdj))
      endif
      ! Adjoint state variable. yu-li 2016.07.26 end
	
	else  ! If forward, allocate inverse variables which are not be used in forward simulation.
        maxnhwdata = 1
	  allocate(lhdata(maxnhwdata),nhwdaet(nctimes),
     +   hdata(maxnhwdata,2),
     +   ctimes(nctimes),porw(maxnhwdata),backhdatait(maxnhwdata))
	  allocate(timeHdata(maxnhwdata))
        allocate(hdatait(maxnhwdata))
        mreadh=0
      
	  allocate(initk(0))
	  allocate(initss(0))
	  allocate(inita(0))
	  allocate(initn(0))
	  allocate(initts(0))
	  allocate(inittr(0))
	  allocate(initRffr_dia(0))
	  allocate(initRssr_dia(0))
	  allocate(initRaar_dia(0))
	  allocate(initRnnr_dia(0))
	  allocate(initRtstsr_dia(0))
	  allocate(initRtrtrr_dia(0))
        
        ! Flux and moisture
        allocate (Q1ms(0,0),Q2ms(0,0),Q3ms(0,0),tnms(0,0))
      endif ! End of if(mponly.ne.1) then
      
      
!-----Read time data from time.dat
!-----Read time info-----
	if (KPROB.eq.1) tomonumtim(:) = 1 ! Added by yu-li at 2015.09.20 to avoid bugs due to no initial value of numtim for steady state problem.
	if (KPROB.GE.2) then   !JSC, change .EQ. to .GE.
        !	modified for sle
        do kct=1,nctimes
          if(tomotimkod(kct)<=0) tmp = -1*tomotimkod(kct)
          if(tomotimkod(kct)>0) 
     & tmp = tomotmax(kct)/tomotimkod(kct) + .999
	    IF ( tmp>Mxprnt ) THEN
            WRITE (string,*) 
     &      ' ERROR: MXPRNT SHOULD BE AT LEAST' , tmp
            CALL PRINTMESSAGE(string)
            call PrintMessage_5(trim(adjustl(string)))
            return
          ENDIF
        enddo
          
          ! Generate outtim(:) for forward problem.
          IF (mponly==1) THEN
            do kct=1,nctimes
              !numtim=tomonumtim(kct)
              !Outtim(:)=tomoouttim(:,kct)
              TMAX=tomoTMAX(kct)
              TIMKOD=tomoTIMKOD(kct)
              !Simtim(:)=tomoSimtim(:,kct)
              
              Call TimeData(numtim,Outtim,TMAX,TIMKOD,Simtim,Mxprnt)
              
              tomonumtim(kct)=numtim
              tomoouttim(:,kct)=Outtim(:)
              tomoSimtim(:,kct)=Simtim(:)
            enddo
              ! yu-li adds Simtim 2015.12.06
              ! Outtim: Time need to be output.
              ! Simtim: Time need to be simulated.
              ! numtim: Number of Simtim
              ! When timkod == 0, Simtim = Outtim
              ! When timkod < 0 or > 0, 
              !     Outtim contains time in time.dat (forward) or InvObs.dat (inversion).
              !     Simtim contains not only Outtim but also source start/end time and
              !             time varying BC time.
          ENDIF
          close(20)
      endif
	
      
!-----read observation well info
      if(allocated(nhead_all)) deallocate (nhead_all)
      if(allocated(Nodhead_all)) deallocate (Nodhead_all)
      if(allocated(name_all)) deallocate (name_all)
      allocate(nhead_all(nctimes))
      allocate(Nodhead_all(nctimes,max_nhead))
      allocate(name_all(nctimes,max_nhead))
      call obvDat(Nodhead_all,nhead_all,name_all,
     &max_nhead,nctimes)
      
      
!-----Read source/sink info-----
      if(allocated(TomoNcelsrc)) deallocate (TomoNcelsrc)
      if(allocated(TomoQcsrc)) deallocate (TomoQcsrc)
      if(allocated(TomoCcsrc)) deallocate (TomoCcsrc)
      if(allocated(TomoStartTime)) deallocate (TomoStartTime)
      if(allocated(TomoendTime)) deallocate (TomoendTime)
      if(allocated(Tomotracstarttime)) deallocate (Tomotracstarttime)
      if(allocated(tomotracendtime)) deallocate (tomotracendtime)
      if(allocated(stime)) deallocate (stime)
      if(allocated(etime)) deallocate (etime)
      if(allocated(tracstime)) deallocate (tracstime)
      if(allocated(tracetime)) deallocate (tracetime)
	allocate(TomoNcelsrc(nctimes,max_nsourc))
      allocate(TomoQcsrc(nctimes,max_nsourc))
      allocate(TomoCcsrc(nctimes,max_nsourc))
      !added by JX, for pumping start and end time
      allocate(TomoStartTime(nctimes,max_nsourc))
      allocate(TomoendTime(nctimes,max_nsourc))
      allocate(Tomotracstarttime(nctimes,max_nsourc))			!! Format change yu-li
      allocate(tomotracendtime(nctimes,max_nsourc))			    !! Format change yu-li
      allocate(stime(max_nsourc),etime(max_nsourc))
      allocate(tracstime(max_nsourc),tracetime(max_nsourc))		!! Format change yu-li
	if (IDS .ne. 0) then	
	  !Open tomography file
		if (nctimes .GE. 1) then
	      call InputTomoData(TomoNcelsrc,TomoQcsrc,
     *        TomoCcsrc,Tomostarttime,tomoendtime,nctimes,nsourc,
     &         Tomotracstarttime,tomotracendtime,pulse,max_nsourc)
          endif
          
          ! Write source/sink info into output.dat
          if(nout==1) then
             do j=1,nctimes
                DO I=1,nsourc(j)
                   WRITE(11,2111) j,TomoNcelsrc(j,I),TomoQcsrc(j,I)!,sng(n22+I-1)
2111               FORMAT ('Stress',i3,' source or sink node ',I6,
     &                     ' stength = ',e13.5)
                enddo
             enddo
          endif
          
          ! Insert pumping start/end time into desired simulated time simtim(:)
          ! and printout time outtim(:).
	    if (KPROB.GE.2) then
          do kct=1,nctimes
              TIMKOD=tomoTIMKOD(kct)
              numtim=tomonumtim(kct)
              Outtim(:)=tomoouttim(:,kct)
              Simtim(:)=tomoSimtim(:,kct)
              if(timkod==0) then
	            do i=1,nsourc(kct)
      call sorttime(tomostarttime(kct,i),Outtim,numtim,Mxprnt)
      call sorttime(tomoendtime(kct,i),Outtim,numtim,Mxprnt)
      call sorttime(tomotracstarttime(kct,i),Outtim,numtim,Mxprnt)
      call sorttime(tomotracendtime(kct,i),Outtim,numtim,Mxprnt)
      call sorttime(tomostarttime(kct,i),Simtim,numtim,Mxprnt)
      call sorttime(tomoendtime(kct,i),Simtim,numtim,Mxprnt)
      call sorttime(tomotracstarttime(kct,i),Simtim,numtim,Mxprnt)
      call sorttime(tomotracendtime(kct,i),Simtim,numtim,Mxprnt)
                  enddo
              else
	            do i=1,nsourc(kct)
      call sorttime(tomostarttime(kct,i),Simtim,numtim ,Mxprnt)
      call sorttime(tomoendtime(kct,i),Simtim,numtim ,Mxprnt)
      call sorttime(tomotracstarttime(kct,i),Simtim,numtim ,Mxprnt)
      call sorttime(tomotracendtime(kct,i),Simtim,numtim ,Mxprnt)
                  enddo
              endif
              tomonumtim(kct)=numtim
              tomoouttim(:,kct)=Outtim(:)
              tomoSimtim(:,kct)=Simtim(:)
          enddo
          endif
      endif         ! End of if (IDS .ne. 0) then 
      
      
!----Read parameter of estimating pumping location and rate
      ! Estimate pumping yuli 2016.05.17 start
      if(mponly==1) then
          pflag=0
      else
          tmax=tomotmax(1)
          call EstPumping(pflag,cxp,cyp,ctp,varp,modelp,
     &pumptCenter, 
     &npdata,lpdata,pdata,pdata_In_pumpt,
     &ntpump,pumpt,tmax)
      endif
      if(allocated(node_to_be_est_pump)) 
     &deallocate(node_to_be_est_pump)
      if(pflag==1) then
	  if(kprob==1 .or. kprob==3) ntpump=1
        if(ntpump>1) then
            if(maxval(timeHdata(1:maxnhwdata))>tmax) then
          write(*,*) 
     &'max obs time in InvObs.dat should <= tmax in time.dat'
          return
            endif
        endif
        open(777,file='node_to_be_est_pump.dat')
        read(777,*) !domain_width_tmp ! Initial width of searching domain. Unit=[L]
        read(777,*) nnode_pump ! Number of pumping well to be estimated
        
        allocate(node_to_be_est_pump(nnode_pump))
      
        do i=1,nnode_pump
          read(777,*) node_to_be_est_pump(i) ! pumping well location. (node number)
        enddo
        close(777)
      else
          ntpump=0
          npdata=0
          allocate(node_to_be_est_pump(0))
      endif
      !if(allocated(pumpt)) deallocate (pumpt)
      !allocate(pumpt(ntpump))
      
      if(allocated(initp)) deallocate (initp)
      if(allocated(p_node)) deallocate (p_node)
      if(allocated(initRppr_dia)) deallocate (initRppr_dia)
      if(mponly.ne.1 .and. pflag==1) then
        allocate(initp(nnode*ntpump))
	  allocate(p_node(nnode*ntpump))
	  allocate(initRppr_dia(nnode_pump*ntpump))
        
        ! Backup initial pumping rate
        do i=1,nnode*ntpump
          initp(i)= 0
        enddo
        do i=1,nsourc(1)
          initp(TomoNcelsrc(1,i))= TomoQcsrc(1,i)
        enddo
      else
	  allocate(initp(0))
        allocate(p_node(0))
	  allocate(initRppr_dia(0))
      endif
      ! Estimate pumping yuli 2016.05.17 end
      
!----Read parameter of estimating pumping location and rate
      ! Estimate boundary head yuli 2017.10.16 start
      if(mponly==1) then
          bchflag=0
      else
          tmax=tomotmax(1)
          call EstBCHead(bchflag,cxBCH,cyBCH,ctBCH,varBCH,modelBCH,
     &BCHtCenter, 
     &nBCHdata,lBCHdata,BCHdata,BCHdata_In_BCHt,
     &ntBCH,BCHt,tmax)
      endif
      if(allocated(node_to_be_est_BCH)) 
     &deallocate(node_to_be_est_BCH)
      if(bchflag==1) then
	  if(kprob==1 .or. kprob==3) ntBCH=1
        if(ntBCH>1) then
            if(maxval(timeHdata(1:maxnhwdata))>tmax) then
          write(*,*) 
     &'max obs time in InvObs.dat should <= tmax in time.dat'
          return
            endif
        endif
        open(777,file='node_to_be_est_BCH.dat')
        read(777,*) !domain_width_tmp ! Initial width of searching domain. Unit=[L]
        read(777,*) nnode_BCH ! Number of pumping well to be estimated
        
        allocate(node_to_be_est_BCH(nnode_BCH))
      
        do i=1,nnode_BCH
          read(777,*) node_to_be_est_BCH(i) ! pumping well location. (node number)
        enddo
        close(777)
      else
          ntBCH=0
          nBCHdata=0
          allocate(node_to_be_est_BCH(0))
      endif
      
	! Backup initial unconditional mean material of each element.
      if(allocated(initBCH)) deallocate (initBCH)
      if(allocated(BCH_node)) deallocate (BCH_node)
      if(allocated(initRoor_dia)) deallocate (initRoor_dia)
      if(mponly.ne.1 .and. bchflag==1) then
        allocate(initBCH(nnode*ntBCH))
	  allocate(BCH_node(nnode*ntBCH))
	  allocate(initRoor_dia(nnode_BCH*ntBCH))
        
        ! Backup initial pumping rate
        do i=1,nnode*ntBCH
          initBCH(i)= 0
        enddo
        
        !! time varying head bc
        !open(90,file='time_vary_h_bc.dat')
        ! Read head from bc.dat or time varying head bc.
        do i=1,ntBCH
            do j=1,nnode
                ! bc.dat
                BCH_node((i-1)*nnode+j)=pmsic(j)
                initBCH((i-1)*nnode+j)=pmsic(j)
                
                ! time varying head bc
                
            enddo
        enddo
        !close(90)
      else
	  allocate(initBCH(0))
        allocate(BCH_node(0))
	  allocate(initRoor_dia(0))
      endif
      ! Estimate boundary head yuli 2017.10.16 end
      
!-----Allocate inversion arrays-----      
      if(mponly.ne.1) then
!-----allocate memory for cov, sens, and rcov	   
      !=============================zone version============================! ! Rubin
      ! create covrance matrixs for zontation approach
      if(allocated(Rfh)) deallocate (Rfh)
      if(allocated(Rsh)) deallocate (Rsh)
      if(allocated(Jfh)) deallocate (Jfh)
      if(allocated(Jsh)) deallocate (Jsh)
      if(allocated(Rffr)) deallocate (Rffr)
      if(allocated(Rssr)) deallocate (Rssr)
      if(allocated(oldRffr)) deallocate (oldRffr)
      if(allocated(oldRssr)) deallocate (oldRssr)
      if(allocated(oldEstf)) deallocate (oldEstf)
      if(allocated(oldests)) deallocate (oldests)
      if(allocated(Estf)) deallocate (Estf)
      if(allocated(ests)) deallocate (ests)
      
      if(allocated(Rhh)) deallocate (Rhh)
      if(allocated(Rhh_backup)) deallocate (Rhh_backup)
      
      ! Update h ! yu-li 2018.12.01
      if(allocated(Rhhr)) deallocate (Rhhr)
      if(allocated(oldRhhr)) deallocate (oldRhhr)
      if(allocated(Rhhr_dia)) deallocate (Rhhr_dia)
      if(allocated(esth)) deallocate (esth)
      if(allocated(oldesth)) deallocate (oldesth)
      if(allocated(inith)) deallocate (inith)
      
      ! fft compression
      if(allocated(Rffr_fft)) deallocate (Rffr_fft)
      if(allocated(Rssr_fft)) deallocate (Rssr_fft)
      if(allocated(Rffr_dia)) deallocate (Rffr_dia)
      if(allocated(Rssr_dia)) deallocate (Rssr_dia)
      if(allocated(oldRffr_fft)) deallocate (oldRffr_fft)
      if(allocated(oldRssr_fft)) deallocate (oldRssr_fft)
      if(allocated(Rppr_dia)) deallocate (Rppr_dia)
      if(allocated(Roor_dia)) deallocate (Roor_dia)
      
      ! Estimate pumping yuli 2016.05.17
      if(allocated(Rph_node)) deallocate (Rph_node)
      if(allocated(Jph_node)) deallocate (Jph_node)
      if(allocated(Rppr_node)) deallocate (Rppr_node)
      if(allocated(oldRppr)) deallocate (oldRppr)
      if(allocated(oldestp)) deallocate (oldestp)
      if(allocated(estp)) deallocate (estp)
      
      ! Unsat.
      if(allocated(Rah)) deallocate (Rah)
      if(allocated(Rnh)) deallocate (Rnh)
      if(allocated(Rtsh)) deallocate (Rtsh)
      if(allocated(Rtrh)) deallocate (Rtrh)
      if(allocated(Jah)) deallocate (Jah)
      if(allocated(Jnh)) deallocate (Jnh)
      if(allocated(Jtsh)) deallocate (Jtsh)
      if(allocated(Jtrh)) deallocate (Jtrh)
      if(allocated(Raar)) deallocate (Raar)
      if(allocated(Rnnr)) deallocate (Rnnr)
      if(allocated(Rtstsr)) deallocate (Rtstsr)
      if(allocated(Rtrtrr)) deallocate (Rtrtrr)
      if(allocated(oldRaar)) deallocate (oldRaar)
      if(allocated(oldRnnr)) deallocate (oldRnnr)
      if(allocated(oldRtstsr)) deallocate (oldRtstsr)
      if(allocated(oldRtrtrr)) deallocate (oldRtrtrr)
      if(allocated(oldEsta)) deallocate (oldEsta)
      if(allocated(oldestn)) deallocate (oldestn)
      if(allocated(oldEstts)) deallocate (oldEstts)
      if(allocated(oldesttr)) deallocate (oldesttr)
      if(allocated(Esta)) deallocate (Esta)
      if(allocated(estn)) deallocate (estn)
      if(allocated(Estts)) deallocate (Estts)
      if(allocated(esttr)) deallocate (esttr)
      
      ! fft compression
      if(allocated(Raar_fft)) deallocate (Raar_fft)
      if(allocated(Rnnr_fft)) deallocate (Rnnr_fft)
      if(allocated(Rtstsr_fft)) deallocate (Rtstsr_fft)
      if(allocated(Rtrtrr_fft)) deallocate (Rtrtrr_fft)
      if(allocated(oldRaar_fft)) deallocate (oldRaar_fft)
      if(allocated(oldRnnr_fft)) deallocate (oldRnnr_fft)
      if(allocated(oldRtstsr_fft)) deallocate (oldRtstsr_fft)
      if(allocated(oldRtrtrr_fft)) deallocate (oldRtrtrr_fft)
      if(allocated(Raar_dia)) deallocate (Raar_dia)
      if(allocated(Rnnr_dia)) deallocate (Rnnr_dia)
      if(allocated(Rtstsr_dia)) deallocate (Rtstsr_dia)
      if(allocated(Rtrtrr_dia)) deallocate (Rtrtrr_dia)
      
      ! Boundary
      if(allocated(Roh_node)) deallocate (Roh_node)
      if(allocated(Joh_node)) deallocate (Joh_node)
      if(allocated(Roor_node)) deallocate (Roor_node)
      if(allocated(oldRoor)) deallocate (oldRoor)
      if(allocated(oldestBCH)) deallocate (oldestBCH)
      if(allocated(estBCH)) deallocate (estBCH)
      
      ! Covariance and Sensitivity Matrix Definition
      ! estp(nnode*ntpump), Estf(nmat)
      ! estp    Estf
      ! [ node1 t1   [ elem1
      !   ...          ...
      !   nnode t1     nmat ]
      !   node1 t2
      !   ...
      !   nnode t2
      !   ... ]
      ! Rppr_node((nnode*ntpump*nnode*ntpump+nnode*ntpump)/2)
      ! Rppr_node (Only store lower left half matrix.)
      ! [          node1 t1, node1 t2, ..., node2 t1, onode2 t2, ...
      !   node1 t1
      !   node1 t2
      !   ...
      !   node2 t1
      !   node2 t2
      !   ...
      !                                                              ]
      ! Rph_node(nnode*ntpump,maxnhwdata)
      ! Rph_node, Jph
      ! [          obw1 t1, obw1 t2, ..., obw2 t1, obw2 t2, ...
      !   node1 t1
      !   ...
      !   nnode t1
      !   node1 t2
      !   ...
      !   nnode t2
      !   ...
      !                                                          ]
      ! Rhh(maxnhwdata,maxnhwdata)
      ! Rhh
      !            pumping event 1                              pumping event 2
      ! [          obw1 t1, obw1 t2, ..., obw2 t1, obw2 t2, ... (Repeat for another pumping event.)
      !   obw1 t1
      !   obw1 t2
      !   ...
      !   obw2 t1
      !   obw2 t2
      !   ...
      !                                                          ]
      
      allocate(Rhh(maxnhwdata,maxnhwdata))
      allocate(Rhh_backup(maxnhwdata,maxnhwdata))
      
      ! Update h ! yu-li 2018.12.01
      open(787,file='hflag.dat')
          read(787,*) hflag
          if(hflag==1) read(787,*) varh
      close(787)
      if(myrank==0) then
          if(hflag==1) call printmessage('Update h')
          if(hflag==1) call printmessage_5('Update h')
      endif
      if(hflag==1) then
          allocate(Rhhr(maxnhwdata,maxnhwdata)) ! Coverance of observed head
          allocate(oldRhhr(maxnhwdata,maxnhwdata))
          allocate(Rhhr_dia(maxnhwdata))
          allocate(esth(maxnhwdata))
          allocate(oldesth(maxnhwdata))
          allocate(inith(maxnhwdata))
          
          esth(:)=0
          inith(:)=hdata(:,2)
      else
          allocate(Rhhr(0,0)) ! Coverance of observed head
          allocate(oldRhhr(0,0))
          allocate(Rhhr_dia(0))
          allocate(esth(0))
          allocate(oldesth(0))
          allocate(inith(0))
      endif
      
!Because of symmetric nature of Rffr,Rssr,Raar,Rnnr, only left lower triangles
!of the matrice are stored.
      ! To avoid multipling error when the integer is too huge.
      !isize = nmat*nmat
      !isize = isize+nmat
      !isize = isize/2
      isize=0
      
      if(fflag==1) then
          !allocate(Rfh(nmat,maxnhwdata))
          !allocate(Jfh(nmat,maxnhwdata))
          allocate(Jfh(0,0))
          allocate(oldEstf(nmat),Estf(nmat))
              allocate(Rffr(isize),oldRffr(isize))
              allocate(Rffr_fft(0,0,0),Rffr_dia(nmat),
     *    oldRffr_fft(0,0,0))
	    do i=1,nmat
		  Estf(i)=0.0
            Rffr_dia(i)=var
	    enddo
      else
          allocate(Rfh(0,0),Jfh(0,0))
          allocate(Rffr(0),oldRffr(0),
     *    Rffr_fft(0,0,0),Rffr_dia(0),oldRffr_fft(0,0,0),
     *    oldEstf(0),Estf(0))
      endif
      if(sflag==1) then
          allocate(Rsh(nmat,maxnhwdata))
          !allocate(Jsh(nmat,maxnhwdata))
          allocate(Jsh(0,0))
          allocate(oldEsts(nmat),Ests(nmat))
              allocate(Rssr(isize),oldRssr(isize))
              allocate(Rssr_fft(0,0,0),Rssr_dia(nmat),
     *    oldRssr_fft(0,0,0))
	    do i=1,nmat
		  ests(i)=0.0
            Rssr_dia(i)=vars
	    enddo
      else
          allocate(Rsh(0,0),Jsh(0,0))
          allocate(Rssr(0),oldRssr(0),
     *    Rssr_fft(0,0,0),Rssr_dia(0),oldRssr_fft(0,0,0),
     *    oldests(0),ests(0))
      endif
      if(aflag==1) then
          allocate(Rah(nmat,maxnhwdata))
          allocate(Jah(nmat,maxnhwdata))
          allocate(oldEsta(nmat),Esta(nmat))
              allocate(Raar(isize),oldRaar(isize))
              allocate(Raar_fft(0,0,0),Raar_dia(nmat),
     *    oldRaar_fft(0,0,0))
	    do i=1,nmat
		  Esta(i)=0.0
	    enddo
      else
          allocate(Rah(0,0),Jah(0,0))
          allocate(Raar(0),oldRaar(0),
     *    Raar_fft(0,0,0),Raar_dia(0),oldRaar_fft(0,0,0),
     *    oldEsta(0),Esta(0))
      endif
      if(nflag==1) then
          allocate(Rnh(nmat,maxnhwdata))
          allocate(Jnh(nmat,maxnhwdata))
          allocate(oldEstn(nmat),Estn(nmat))
              allocate(Rnnr(isize),oldRnnr(isize))
              allocate(Rnnr_fft(0,0,0),Rnnr_dia(nmat),
     *    oldRnnr_fft(0,0,0))
	    do i=1,nmat
		  estn(i)=0.0
	    enddo
      else
          allocate(Rnh(0,0),Jnh(0,0))
          allocate(Rnnr(0),oldRnnr(0),
     *    Rnnr_fft(0,0,0),Rnnr_dia(0),oldRnnr_fft(0,0,0),
     *    oldestn(0),estn(0))
      endif
      if(tsflag==1) then
          allocate(Rtsh(nmat,maxnhwdata))
          allocate(Jtsh(nmat,maxnhwdata))
          allocate(oldEstts(nmat),Estts(nmat))
              allocate(Rtstsr(isize),oldRtstsr(isize))
              allocate(Rtstsr_fft(0,0,0),Rtstsr_dia(nmat),
     *    oldRtstsr_fft(0,0,0))
	    do i=1,nmat
		  Estts(i)=0.0
	    enddo
      else
          allocate(Rtsh(0,0),Jtsh(0,0))
          allocate(Rtstsr(0),oldRtstsr(0),
     *    Rtstsr_fft(0,0,0),Rtstsr_dia(0),oldRtstsr_fft(0,0,0),
     *    oldEstts(0),Estts(0))
      endif
      if(trflag==1) then
          allocate(Rtrh(nmat,maxnhwdata))
          allocate(Jtrh(nmat,maxnhwdata))
          allocate(oldEsttr(nmat),Esttr(nmat))
              allocate(Rtrtrr(isize),oldRtrtrr(isize))
              allocate(Rtrtrr_fft(0,0,0),Rtrtrr_dia(nmat),
     *    oldRtrtrr_fft(0,0,0))
	    do i=1,nmat
		  esttr(i)=0.0
	    enddo
      else
          allocate(Rtrh(0,0),Jtrh(0,0))
          allocate(Rtrtrr(0),oldRtrtrr(0),
     *    Rtrtrr_fft(0,0,0),Rtrtrr_dia(0),oldRtrtrr_fft(0,0,0), 
     *    oldesttr(0),esttr(0))
      endif
      if(pflag==1) then
          ! To avoid multipling error when the integer is too huge.
          Rppr_size = nnode_pump*ntpump
          Rppr_size = Rppr_size*nnode_pump
          Rppr_size = Rppr_size*ntpump
          Rppr_size = Rppr_size+nnode_pump*ntpump
          Rppr_size = Rppr_size/2
          Rppr_size = 0
          !allocate(Rph_node(nnode_pump*ntpump,maxnhwdata))
          !allocate(Jph_node(nnode_pump*ntpump,maxnhwdata))
         allocate(Rppr_node(Rppr_size),
     *    oldRppr(Rppr_size),Rppr_dia(nnode_pump*ntpump),
     *    oldestp(nnode_pump*ntpump),estp(nnode_pump*ntpump))
          do i=1,Rppr_size
		  Rppr_node(i)=0.0
	    enddo
	    do i=1,nnode_pump*ntpump
		  estp(i)=0.0
            Rppr_dia(i)=varp
	    enddo
          !do i=1,maxnhwdata
          !  do j=1,nnode_pump*ntpump
          !    Rph_node(j,i)=0
          !    Jph_node(j,i)=0
          !  enddo
          !enddo
      else
          allocate(Rph_node(0,0))
          allocate(Jph_node(0,0))
          allocate(Rppr_node(0),
     *    oldRppr(0),Rppr_dia(0),
     *    oldestp(0),estp(0))
      endif
      if(bchflag==1) then
          ! To avoid multipling error when the integer is too huge.
          Roor_size = nnode_BCH*ntBCH
          Roor_size = Roor_size*nnode_BCH
          Roor_size = Roor_size*ntBCH
          Roor_size = Roor_size+nnode_BCH*ntBCH
          Roor_size = Roor_size/2
          allocate(Roh_node(nnode_BCH*ntBCH,maxnhwdata))
          allocate(Joh_node(nnode_BCH*ntBCH,maxnhwdata))
         allocate(Roor_node(Roor_size),
     & oldRoor(Roor_size),Roor_dia(nnode_BCH*ntBCH),
     & oldestBCH(nnode_BCH*ntBCH),
     & estBCH(nnode_BCH*ntBCH))
          do i=1,Roor_size
		  Roor_node(i)=0.0
	    enddo
	    do i=1,nnode_BCH*ntBCH
		  estBCH(i)=0.0
	    enddo
          do i=1,maxnhwdata
            do j=1,nnode_BCH*ntBCH
              Roh_node(j,i)=0
              Joh_node(j,i)=0
            enddo
          enddo
      else
          allocate(Roh_node(0,0))
          allocate(Joh_node(0,0))
          allocate(Roor_node(0),
     *    oldRoor(0),Roor_dia(0),
     *    oldestBCH(0),estBCH(0))
      endif
      
      else ! mponly==1
          ! Parameters for inverse.
          ! If forward only, these are dummy.
          ! We still need to define them so we can call mainsb without error.
      endif
      
!---------------------------------------------------------------------------
      if(myrank==0) then
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      if(ModDims23==2) 
     & call mat_tecplot(NNodeMat,nmat,nodmat,nelem,NodMatMat,
     & x,y,nnode)
      if(ModDims23==3) 
     & call mat_tecplot_3D(NNodeMat,nmat,nodmat,nelem,NodMatMat,
     & x,y,z,nnode)
      ! Plot well location in geometry form.
      if(ModDims23==2) 
     & call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,90)
      if(ModDims23==3) 
     & call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,90)
      close(90)
      ! Write well locations (obwell.dat and sources.dat) into tecplot format ! Added by yu-li 2015.09.29
      call well_tecplot(Nelsrc,Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,idhead,
     &      TomoNcelsrc,nctimes,mponly,ids)
      if(ModDims23==3) 
     & call well_tecplot_name(Nsourc,ObvWellTecplot,
     &      ObvWellNameTecplot,nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,idhead,
     &      TomoNcelsrc,nctimes,mponly,ids)
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
!---------------------------------------------------------------------------
C---- generate nodal connectivity from element data. This will be used
C---- to store the coefficient matrix
    !  CALL CONECT(LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,NODMAT,NODEL,
    ! *            NTOTAL)
      if(ModDims23==2) 
     & CALL CONECT(Locate,MBAND,Nconct,Ndiag,NELEM,NNODE,
     * nodmat,Nodel,Ntotal)
      
      ! 3-D
      ! Flow
!	call CONECTFLOW(LOCATE,MBAND,NCONCT,NDIAG,
!     +            NELEM,NNODE,NODMAT,NODEL,NTOTAL)
	if(ModDims23==3) 
     & call CONECTFLOW(Locate,MBAND,Nconct,Ndiag,
     +            NELEM,NNODE,nodmat,Nodel,Ntotal)
    !  if(kprob==3 .or. kprob==4) then
    !  call CONECT(LOCATE,MBAND,NCONCT,NDIAG,NELEM,
    ! +            NNODE,NODMAT,NODEL,NTOTAL,P)
    !  endif
      
      if(mponly/=1) then
          ! If doing inversion.
          close(11) ! output.dat
          !close(3) ! breakthrough.dat
          !close(4,status='delete') ! hydrograph-temp
          !close(54,status='delete') ! FwdObs.dat
          validationFlag=0
          goto 105
      endif
      
      ! Generate conduit
      goto 8876
      open(447,file='q.dat')
      if(ModDims23==2) then
          do i=1,nnode
              read(447,*) q1(i),q2(i)
          enddo
      elseif(ModDims23==3) then
          do i=1,nnode
              read(447,*) q1(i),q2(i),q3(i)
          enddo
      endif
      close(447)
      
      open(447,file='inlet.dat')
      read(447,*) ninlet
      allocate(inlet(max(1,ninlet)),karst(max(1,ninlet)))
      do i=1,ninlet
          read(447,*) inlet(i)
      enddo
      close(447)
      !open(447,file='inletxy.dat')
      !do i=1,ninlet
      !    n=inlet(i)
      !    write(447,*) x(n),y(n),z(n)
      !enddo
      !close(447)
      
      ! Nconct: node number surrounds a node
      ! Locate: number of element surrounds a node
      ! NODEL: element number surrounds a node
      
      ! Generate the random seed
      call RANDOM_SEED()
      
      nkarst=0
      do i=1,ninlet
          !k=inlet(i)
          
          nkarst=nkarst+1
          call ensure_int(karst,nkarst)
          karst(nkarst)=inlet(i) ! conduit node number
          do while(.true.)
              
              k=karst(nkarst)          ! base point
              nkarst=nkarst+1
              call ensure_int(karst,nkarst)
          
              ! check whether at the boundary
              count=0
              do j=1,MBAND
                  if(Nconct(k,j)>0) count=count+1
              enddo
              if(ModDims23==2 .and. count<=6) then
                  nkarst=nkarst-1
                  exit
              endif
              if(ModDims23==3 .and. count<=18) then
                  nkarst=nkarst-1
                  exit
              endif
              
              ! Move to the next node by following the flux directions
              ! Add random walk
              CALL RANDOM_NUMBER(randnum)
              randnum=randnum*1000000
              count=mod(int(randnum),3)-1
              
              if(ModDims23==2) then
                  if(q1(k)<0) then
                      if(abs(q2(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,4+count) ! conduit node number
                      elseif(q2(k)>=0) then ! abs(q2(k))>=abs(q1(k))
                          karst(nkarst)=Nconct(k,8+count)
                      else
                          karst(nkarst)=Nconct(k,2+count)
                      endif
                  else ! q1(k)>=0
                      if(abs(q2(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,6+count)
                      elseif(q2(k)>=0) then !abs(q2(k))>=abs(q1(k))
                          karst(nkarst)=Nconct(k,8+count)
                      else
                          karst(nkarst)=Nconct(k,2+count)
                      endif
                  endif
              else !if(ModDims23==3) then
                  if(q1(k)<0 .and. q2(k)<0) then
                      if(abs(q2(k))<abs(q1(k)) .and. 
     &                   abs(q3(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,13+count) ! conduit node number
                          
                      elseif(abs(q2(k))>=abs(q1(k)) .and. 
     &                       abs(q3(k))<abs(q2(k))) then
                          karst(nkarst)=Nconct(k,11+count)
                      elseif(q3(k)>=0) then
                          karst(nkarst)=Nconct(k,23+count)
                      else !if(q3(k)<0)
                          karst(nkarst)=Nconct(k,5+count)
                      endif
                  elseif(q1(k)>=0 .and. q2(k)<0) then
                      if(abs(q2(k))<abs(q1(k)) .and. 
     &                   abs(q3(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,15+count)
                          
                      elseif(abs(q2(k))>=abs(q1(k)) .and. 
     &                       abs(q3(k))<abs(q2(k))) then
                          karst(nkarst)=Nconct(k,11+count)
                      elseif(q3(k)>=0) then
                          karst(nkarst)=Nconct(k,23+count)
                      else !if(q3(k)<0)
                          karst(nkarst)=Nconct(k,5+count)
                      endif
                  elseif(q1(k)<0 .and. q2(k)>=0) then
                      if(abs(q2(k))<abs(q1(k)) .and. 
     &                   abs(q3(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,13+count)
                          
                      elseif(abs(q2(k))>=abs(q1(k)) .and. 
     &                       abs(q3(k))<abs(q2(k))) then
                          karst(nkarst)=Nconct(k,17+count)
                      elseif(q3(k)>=0) then
                          karst(nkarst)=Nconct(k,23+count)
                      else !if(q3(k)<0)
                          karst(nkarst)=Nconct(k,5+count)
                      endif
                  elseif(q1(k)>=0 .and. q2(k)>=0) then
                      if(abs(q2(k))<abs(q1(k)) .and. 
     &                   abs(q3(k))<abs(q1(k))) then
                          karst(nkarst)=Nconct(k,15+count)
                          
                      elseif(abs(q2(k))>=abs(q1(k)) .and. 
     &                       abs(q3(k))<abs(q2(k))) then
                          karst(nkarst)=Nconct(k,17+count)
                      elseif(q3(k)>=0) then
                          karst(nkarst)=Nconct(k,23+count)
                      else !if(q3(k)<0)
                          karst(nkarst)=Nconct(k,5+count)
                      endif
                  endif
              endif
          enddo
      enddo
      
      p(:)=0
      do i=1,nkarst
          n=karst(i)
          p(n)=1
      enddo
      open(447,file='karst.dat')
      do i=1,nnode
          write(447,*) p(i)
      enddo
      close(447)
      
      
      ! Convert conduit from node to element
      do i=1,nkarst
          n=karst(i)
          do j=1,nelem
              m=NodMatMat(j,1) ! node number
              if(m==n) then
                  SATK_MatGrid(:,j)=10
                  exit
              endif
          enddo
      enddo
      
      
      !open(447,file='karst.dat')
      !do i=1,nnode
      !    read(447,*) p(i)
      !enddo
      !close(447)
      !SATK_MatGrid(:,:)=0
      !do i=1,nnode
      !    if(p(i)==1) then
      !    do j=1,nelem
      !        m=NodMatMat(j,1) ! node number
      !        if(m==i) then
      !            SATK_MatGrid(:,j)=1
      !            exit
      !        endif
      !    enddo
      !    endif
      !enddo
      open(447,file='karst_mat.dat')
      do i=1,nelem
          write(447,*) SATK_MatGrid(1,i)
      enddo
      close(447)
      
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      if(ModDims23==2) 
     & call mat_tecplot(NNodeMat,nmat,nodmat,nelem,NodMatMat,
     & x,y,nnode)
      if(ModDims23==3) 
     & call mat_tecplot_3D(NNodeMat,nmat,nodmat,nelem,NodMatMat,
     & x,y,z,nnode)
      ! Plot well location in geometry form.
      if(ModDims23==2) 
     & call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,90)
      if(ModDims23==3) 
     & call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,90)
      close(90)
      
      
      return
8876  continue
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!                                                               !!
!! The Forward part starts from here.                            !!
!!                                                               !!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! 
C- Solve for mean pressure.
C  Assuming the input files contain the mean material properties
      
	if(myrank==0) call cpu_time(time_start)
101   continue
      validationFlag = 0  ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
            ! validationFlag
            ! 0: do not run validation.
            ! 1: run validation.
	do kct=1,nctimes
          ! Forward problem is not parallel version. yu-li
          if(ForParaFlag==0) then
              if(myrank/=0) exit
          endif
         
          ! Variables of grabbing head, flux...... at specific time in inverse problem.
          ! Store head data into hdatait(:) for different pumping event.
          ! nhwdata: Number of observed data of each stress.
          ! nhwdaet(kct): Number of observed data of each stress.
          ! ndb/nde: Start/End column of Jfh, Rfh, Rhh, hdatait of each stress.
          if (kct == 1)  then
		  ndb=1
		  nhwdata=nhwdaet(kct)
		  nde=nhwdaet(kct)
	    else
		  ndb=ndb+nhwdata
		  nhwdata=nhwdaet(kct)
		  nde=nde+nhwdata
          endif
          
          !! Parallel
          !ndb=1
          !nhwdata=nhwdaet(1)
          !nde=nhwdaet(1)
	    !do i=2,kct
		!  ndb=ndb+nhwdaet(kct-1)
		!  nhwdata=nhwdaet(kct)
		!  nde=nde+nhwdaet(kct)
	    !enddo
          
	    ! Update time info
          call UpdateTimeDat(kct,nctimes,kprob,Mxprnt,
     & DT,DTMAX,DTMUL,TMAX,maxred,TIMKOD,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & Outtim,Simtim,tomoOuttim,tomoSimtim,
     & numtim,tomonumtim)
          
	    ! Update pumping event and observation wells info.
          ! Change sng(12), Csourc, ...... to the next pumping event and do forward again.
		  call UpdateSrcDat(kct,nctimes,max_nsourc,
     & Nelsrc,Qsourc,Csourc,stime,etime,tracstime,tracetime,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime)
          
          !-----Update observation well info
          call UpdateObvDat(Nodhead_all,nhead_all,name_all,
     &                      max_nhead,nctimes,Nodhead,nhead,
     &                      idhead,observationame,nbtc,idbtc,kct)
	
          ! Reset dt
	    ddt=dt
          
          ! Reset kode
          do i=1,nnode
              kode(i)=kode_backup(i) ! Type of flow boundary condition
          enddo
          if(kprob>=3) kodec(:)=kodec_backup(:)
          
      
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
     *mponly,validationFlag,    ! Validation flag
     *recovertime,tracstime,tracetime,
     *q_seepage_bc,kct,Simtim,
     *pflag,NodMatMat,p_node,ntpump,pumpt,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,cms,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
	    

          if(myrank==0) CALL PRINTMESSAGE('mainsb called')
          if(myrank==0) CALL PRINTMESSAGE_5('mainsb called')
          if(mreadh.eq.1)then
              CALL PRINTMESSAGE('mean pressure read from file pm.dat')
          else
            if(myrank==0) then
              CALL PRINTMESSAGE( 'done with mean head calculation')
              write(string,*) "stress ",kct," done."
              CALL PRINTMESSAGE(string)
              CALL PRINTMESSAGE_5(trim(adjustl(string)))
            endif
          endif  
         
         !-----------!JSC, begins
         if(mponly==1 .and. idhead==1) then
             if(myrank==0) then
         ! Forward output into FwdObs-Stress#.dat
             !if(kprob==1) then
             !   numt=1
             !else
             !   !numt=tmax/dt+100 ! Fully sat.
             !   !numt=13000 ! Fully sat.
             !   !numt=tmax/dt+10000 ! Variable sat.
             !endif
             if(allocated(obvtime)) deallocate (obvtime)
           if(allocated(obvhead_pressure)) deallocate (obvhead_pressure)
             if(allocated(obvhead_total)) deallocate (obvhead_total)
             if(allocated(obvmoisture)) deallocate (obvmoisture) 
             if(allocated(obvconc)) deallocate (obvconc)
             if(allocated(obvfx)) deallocate (obvfx)
             if(allocated(obvfy)) deallocate (obvfy)
             allocate(obvtime(numt))
             allocate(obvhead_pressure(Nhead,numt))
             allocate(obvhead_total(Nhead,numt))
             allocate(obvmoisture(Nhead,numt))
             allocate(obvfx(Nhead,numt))
             allocate(obvfy(Nhead,numt))
             IF (Kprob==3 .OR. Kprob==4) then
                allocate(obvconc(Nhead,numt))
             else
                allocate(obvconc(1,1))
             endif
         
             Call printout_FwdObs_Stress(kct,kprob,Nhead,
     &kfltyp,x,y,nnode,observationame,Nodhead,
     &max_nhead,count,
     &obvtime,obvhead_pressure,obvhead_total,
     &obvmoisture,obvconc,obvfx,obvfy,numt)
    !         Call printout_FwdObs_Stress_paraview(kct,kprob,Nhead,
    ! &kfltyp,x,y,nnode,observationame,Nodhead,
    ! &max_nhead,count,
    ! &obvtime,obvhead_pressure,obvhead_total,
    ! &obvmoisture,obvconc,obvfx,obvfy,numt)
          
          
             ! Forward output into FwdObs.dat for inverse input files.
             ! Added by yu-li 2015.10.06
             call printout_FwdObs_for_inverse(nhead,kfltyp,ihead,count,
     &              Nodhead,obvtime,obvhead_pressure,obvhead_total,
     &              obvfx,obvfy,obvmoisture,
     &              obvconc,Nnode,observationame,kct,kprob)
            endif
         endif ! End of if(mponly==1 .and. idhead==1) then
         
      enddo ! End of do kct=1,nctimes
      
      if(myrank==0) then
      CALL PRINTMESSAGE("The program terminates normally!")
      CALL PRINTMESSAGE_5("The program terminates normally!")
      CALL PRINTMESSAGE("Please run Tecplot to view the result.")
      CALL PRINTMESSAGE_5("Please run Tecplot to view the result.")
      endif
! MMOC = 1
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      !close(1) !JX,
      !close(21) ! obwell.dat
      close(11) ! output.dat
      !close(3) ! breakthrough.dat
      close(4) ! hydrograph-temp
      close(54) ! FwdObs.dat
      !open(757,file='ininode.dat')
      !do i=1,nnode
      !write(757,*) sng(n10+i-1)
      !enddo
      !close(757)
      
      if(myrank==0) then
          call cpu_time(time_end)
	    time_all=time_end-time_start
	    write(string,'("Total elapsed time is: ",
     *        f10.3," seconds")') time_all
	    CALL PRINTMESSAGE(string)
          CALL PRINTMESSAGE_5(trim(adjustl(string)))
          CALL PRINTMESSAGE('')
          CALL PRINTMESSAGE_5('')
      endif
      
      !close(1) ! rstart.dat
      if(mponly==1) then
          return
      endif
      
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!                                                               !!
!! The inverse part starts from here.                            !!
!!                                                               !!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
105   continue
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) call cpu_time(time_begin)
      niter=0        ! number of iteration.
      nout=0 ! Turn off printout in mainsb
      ohisq(:)=9999999
      
      tol1=1.
	tols1=1.
	tola1=1.
	toln1=1.
	tolts1=1.
	toltr1=1.
      tolp1=1.
	tol2 = 9999999
	tols2 = 9999999
	tola2 = 9999999
	toln2 = 9999999
	tolts2 = 9999999
	toltr2 = 9999999
      tolp2 = 9999999
	nrec(:)=0 ! Number of reduction. Adjust of dynamic stabilizer werr.
	devg(:)=.true.
      pvar=0.
	pvars=0.
      pvara=0.
      pvarn=0.
	pvarts=0.
	pvartr=0.
      pvarp=0.
      psad=0.
      
      ! Pumping location and pumping rate estimation yu-li 2016.06.29
      if(pflag==1) then
        pflag3=0
        pflag2=0
        pflag=1
      else
        pflag3=0
        pflag2=0
        pflag=0
      endif
      
      ! Effective field (assume to be homogeneous)
      if(HomoFlag==1) then
          if(fflag==1) then
            Rffr(:)=0
            do n=1,nzone
                Rffr(n*(n+1)/2)=var
            enddo
          endif
          if(sflag==1) then
            Rssr(:)=0
            do n=1,nzone
                Rssr(n*(n+1)/2)=vars
            enddo
          endif
          if(aflag==1) then
            Raar(:)=0
            do n=1,nzone
                Raar(n*(n+1)/2)=vara
            enddo
          endif
          if(nflag==1) then
            Rnnr(:)=0
            do n=1,nzone
                Rnnr(n*(n+1)/2)=varn
            enddo
          endif
          if(tsflag==1) then
            Rtstsr(:)=0
            do n=1,nzone
                Rtstsr(n*(n+1)/2)=varts
            enddo
          endif
          if(trflag==1) then
            Rtrtrr(:)=0
            do n=1,nzone
                Rtrtrr(n*(n+1)/2)=vartr
            enddo
          endif
          
        !goto 336!!!!yuli 2017.04.15 ! turn off?
      endif
      
      
      ! In the following code,
      ! When pflag=1, assigned pumping well is the true location.
      ! When pflag2=1, the program will search the possible pumping well location.
      ! When pflag3=1, use sensitivity to calculate location moving direction. (Sensitivity still has bugs)
      
    !  if((fflag==1 .or. sflag==1 .or. pflag==1 .or. 
    ! &    aflag==1 .or. nflag==1 .or. tsflag==1 .or. trflag==1)) then
    !  
    !  !elseif(pflag2/=1 .or. pflag3/=1) then
    !  !    return
    !  else
    !      ! Estimate pumping only
    !      goto 336
    !  !elseif(bchflag==1) then
    !  !    ! If fully sat., only need to do adjoint once.
    !  !    ! If variably sat., need to calculate adjoint for each iteration.
    !  endif
      
      !goto 444 ! Plot well only
!---------------------------------------------------------------------------
      ! LU Decomposition
      if(allocated(L)) deallocate (L)
	allocate(L(maxnhwdata,maxnhwdata))
      ! QR Decomposition
      if(allocated(cQR)) deallocate (cQR)
      if(allocated(aQR)) deallocate (aQR)
	allocate(cQR(maxnhwdata))
	allocate(aQR(maxnhwdata,maxnhwdata))
      
      ! ROSLE yu-li 2019.01
      open(10,file='nkl.dat')
      read(10,*) nkl
      read(10,*) delta(1),delta(2)
      close(10)
      !nkl=30 ! Number of kept eigenvalue in Karhunen-Loeve Expansion
      if(nkl>nmat) nkl=nmat
      if(pflag==1) then
          if(nkl>nnode_pump*ntpump) nkl=nnode_pump*ntpump
      endif
      !delta=0.001*nmat   !!! Not delta=0.001/nmat
      
      if(allocated(gf)) deallocate (gf)
      if(allocated(Lamdaf)) deallocate (Lamdaf)
      if(allocated(Hfh)) deallocate (Hfh)
      if(allocated(Jfh)) deallocate (Jfh)
      
      if(allocated(gs)) deallocate (gs)
      if(allocated(Lamdas)) deallocate (Lamdas)
      if(allocated(Hsh)) deallocate (Hsh)
      if(allocated(gs)) deallocate (gs)
      if(allocated(Lamdas)) deallocate (Lamdas)
      if(allocated(Jsh)) deallocate (Jsh)
      
      if(allocated(ga)) deallocate (ga)
      if(allocated(Lamdaa)) deallocate (Lamdaa)
      if(allocated(Hah)) deallocate (Hah)
      
      if(allocated(gn)) deallocate (gn)
      if(allocated(Lamdan)) deallocate (Lamdan)
      if(allocated(Hnh)) deallocate (Hnh)
      
      if(allocated(gts)) deallocate (gts)
      if(allocated(Lamdats)) deallocate (Lamdats)
      if(allocated(Htsh)) deallocate (Htsh)
      
      if(allocated(gtr)) deallocate (gtr)
      if(allocated(Lamdatr)) deallocate (Lamdatr)
      if(allocated(Htrh)) deallocate (Htrh)
      
      if(allocated(gp)) deallocate (gp)
      if(allocated(Lamdap)) deallocate (Lamdap)
      if(allocated(Hph)) deallocate (Hph)
      
      open(777,file='function.dat')
      read(777,*)                 ! 2: 2-D. 3: 3-D.
      read(777,*)                 ! 1: unconfined. 0: confined.
      read(777,*)                 ! 0: nctimes parallel. 1: solver parallel.
      read(777,*)                 ! 0: Pert. 1: Adj.
      read(777,*) rp,rq1,rq2,rq3,rq,rw,rc,rcq
      read(777,*) Covoption       ! 1: Reduced order by SVD. 2: Fully matrix. 3: No update.
      close(777)
      
      if(Covoption==1) then
          
      if(fflag==1) then
          allocate(gf(nmat,nkl)) ! Engenvector
          allocate(Lamdaf(nkl)) ! Eigenvalue
          allocate(Hfh(maxnhwdata,nkl)) ! sensitivity
          !allocate(Jfh(nmat,maxnhwdata)) ! sensitivity
          allocate(Jfh(0,0)) ! sensitivity
          
          if(allocated(Hfh2)) deallocate (Hfh2)
          if(ERTflag==0) allocate(Hfh2(0,0))
          if(ERTflag==1) allocate(Hfh2(maxnhwdata,nkl))
          allocate(Jfh2(0,0))
      else
          allocate(gf(0,0)) ! Engenvector
          allocate(Lamdaf(0)) ! Eigenvalue
          allocate(Hfh(0,0)) ! sensitivity
          allocate(Jfh(0,0)) ! sensitivity
          
          if(allocated(Hfh2)) deallocate (Hfh2)
          if(ERTflag==0) allocate(Hfh2(0,0))
          if(ERTflag==1) allocate(Hfh2(0,0))
      endif
      if(sflag==1) then
          allocate(gs(nmat,nkl)) ! Engenvector
          allocate(Lamdas(nkl)) ! Eigenvalue
          allocate(Hsh(maxnhwdata,nkl)) ! sensitivity
          !allocate(Jsh(nmat,maxnhwdata)) ! sensitivity
          allocate(Jsh(0,0)) ! sensitivity
          
          if(allocated(Hsh2)) deallocate (Hsh2)
          if(ERTflag==0) allocate(Hsh2(0,0))
          if(ERTflag==1) allocate(Hsh2(maxnhwdata,nkl))
          allocate(Jsh2(0,0))
      else
          allocate(gs(0,0)) ! Engenvector
          allocate(Lamdas(0)) ! Eigenvalue
          allocate(Hsh(0,0)) ! sensitivity
          allocate(Jsh(0,0)) ! sensitivity
          
          if(allocated(Hsh2)) deallocate (Hsh2)
          if(ERTflag==0) allocate(Hsh2(0,0))
          if(ERTflag==1) allocate(Hsh2(0,0))
      endif
      if(aflag==1) then
          allocate(ga(nmat,nkl)) ! Engenvector
          allocate(Lamdaa(nkl)) ! Eigenvalue
          allocate(Hah(maxnhwdata,nkl)) ! sensitivity
      else
          allocate(ga(0,0)) ! Engenvector
          allocate(Lamdaa(0)) ! Eigenvalue
          allocate(Hah(0,0)) ! sensitivity
      endif
      if(nflag==1) then
          allocate(gn(nmat,nkl)) ! Engenvector
          allocate(Lamdan(nkl)) ! Eigenvalue
          allocate(Hnh(maxnhwdata,nkl)) ! sensitivity
      else
          allocate(gn(0,0)) ! Engenvector
          allocate(Lamdan(0)) ! Eigenvalue
          allocate(Hnh(0,0)) ! sensitivity
      endif
      if(tsflag==1) then
          allocate(gts(nmat,nkl)) ! Engenvector
          allocate(Lamdats(nkl)) ! Eigenvalue
          allocate(Htsh(maxnhwdata,nkl)) ! sensitivity
      else
          allocate(gts(0,0)) ! Engenvector
          allocate(Lamdats(0)) ! Eigenvalue
          allocate(Htsh(0,0)) ! sensitivity
      endif
      if(trflag==1) then
          allocate(gtr(nmat,nkl)) ! Engenvector
          allocate(Lamdatr(nkl)) ! Eigenvalue
          allocate(Htrh(maxnhwdata,nkl)) ! sensitivity
      else
          allocate(gtr(0,0)) ! Engenvector
          allocate(Lamdatr(0)) ! Eigenvalue
          allocate(Htrh(0,0)) ! sensitivity
      endif
      if(pflag==1) then
          allocate(gp(nmat,nkl)) ! Engenvector
          allocate(Lamdap(nkl)) ! Eigenvalue
          allocate(Hph(maxnhwdata,nkl)) ! sensitivity
      else
          allocate(gp(0,0)) ! Engenvector
          allocate(Lamdap(0)) ! Eigenvalue
          allocate(Hph(0,0)) ! sensitivity
      endif
      
      elseif(Covoption==2) then
      
      if(allocated(Rffr)) deallocate (Rffr)
      if(allocated(Rssr)) deallocate (Rssr)
      if(allocated(Raar)) deallocate (Raar)
      if(allocated(Rnnr)) deallocate (Rnnr)
      if(allocated(Rtstsr)) deallocate (Rtstsr)
      if(allocated(Rtrtrr)) deallocate (Rtrtrr)
      if(allocated(Rfh)) deallocate (Rfh)
      if(allocated(Rsh)) deallocate (Rsh)
      if(allocated(Rah)) deallocate (Rah)
      if(allocated(Rnh)) deallocate (Rnh)
      if(allocated(Rtsh)) deallocate (Rtsh)
      if(allocated(Rtrh)) deallocate (Rtrh)
      if(allocated(Jfh)) deallocate (Jfh)
      if(allocated(Jsh)) deallocate (Jsh)
      if(allocated(Jah)) deallocate (Jah)
      if(allocated(Jnh)) deallocate (Jnh)
      if(allocated(Jtsh)) deallocate (Jtsh)
      if(allocated(Jtrh)) deallocate (Jtrh)
      
!Because of symmetric nature of Rffr,Rssr,Raar,Rnnr, only left lower triangles
!of the matrice are stored.
          ! Avoid multipling error when the integer is too huge.
          if(fftFlag/=1) then
              do i=1,nmat
                  isize=isize+nmat
              enddo
              !isize = nmat*nmat
              isize = isize+nmat
              isize = isize/2
          endif
          
          allocate(gf(0,0),Lamdaf(0),Hfh(0,0),Hfh2(0,0),Hsh2(0,0))
          allocate(gs(0,0),Lamdas(0),Hsh(0,0))
          allocate(ga(0,0),Lamdaa(0),Hah(0,0))
          allocate(gn(0,0),Lamdan(0),Hnh(0,0))
          allocate(gts(0,0),Lamdats(0),Htsh(0,0))
          allocate(gtr(0,0),Lamdatr(0),Htrh(0,0))
          allocate(gp(0,0),Lamdap(0),Hph(0,0))
          if(fflag==1) then
              allocate(Rffr(isize))
              allocate(Rfh(nmat,maxnhwdata))
              allocate(Jfh(nmat,maxnhwdata))
              
              if(allocated(Jfh2)) deallocate (Jfh2)
              if(ERTflag==0) allocate(Jfh2(0,0))
              if(ERTflag==1) allocate(Jfh2(nmat,maxnhwdata))
          else
              allocate(Rffr(0))
              allocate(Rfh(0,0))
              allocate(Jfh(0,0))
          endif
          if(sflag==1) then
              allocate(Rssr(isize))
              allocate(Rsh(nmat,maxnhwdata))
              allocate(Jsh(nmat,maxnhwdata))
              
              if(allocated(Jsh2)) deallocate (Jsh2)
              if(ERTflag==0) allocate(Jsh2(0,0))
              if(ERTflag==1) allocate(Jsh2(nmat,maxnhwdata))
          else
              allocate(Rssr(0))
              allocate(Rsh(0,0))
              allocate(Jsh(0,0))
          endif
          if(aflag==1) then
              allocate(Raar(isize))
              allocate(Rah(nmat,maxnhwdata))
              allocate(Jah(nmat,maxnhwdata))
          else
              allocate(Raar(0))
              allocate(Rah(0,0))
              allocate(Jah(0,0))
          endif
          if(nflag==1) then
              allocate(Rnnr(isize))
              allocate(Rnh(nmat,maxnhwdata))
              allocate(Jnh(nmat,maxnhwdata))
          else
              allocate(Rnnr(0))
              allocate(Rnh(0,0))
              allocate(Jnh(0,0))
          endif
          if(tsflag==1) then
              allocate(Rtstsr(isize))
              allocate(Rtsh(nmat,maxnhwdata))
              allocate(Jtsh(nmat,maxnhwdata))
          else
              allocate(Rtstsr(0))
              allocate(Rtsh(0,0))
              allocate(Jtsh(0,0))
          endif
          if(trflag==1) then
              allocate(Rtrtrr(isize))
              allocate(Rtrh(nmat,maxnhwdata))
              allocate(Jtrh(nmat,maxnhwdata))
          else
              allocate(Rtrtrr(0))
              allocate(Rtrh(0,0))
              allocate(Jtrh(0,0))
          endif
      elseif(Covoption==3) then
      
      if(allocated(Rffr)) deallocate (Rffr)
      if(allocated(Rssr)) deallocate (Rssr)
      if(allocated(Raar)) deallocate (Raar)
      if(allocated(Rnnr)) deallocate (Rnnr)
      if(allocated(Rtstsr)) deallocate (Rtstsr)
      if(allocated(Rtrtrr)) deallocate (Rtrtrr)
      if(allocated(Rfh)) deallocate (Rfh)
      if(allocated(Rsh)) deallocate (Rsh)
      if(allocated(Rah)) deallocate (Rah)
      if(allocated(Rnh)) deallocate (Rnh)
      if(allocated(Rtsh)) deallocate (Rtsh)
      if(allocated(Rtrh)) deallocate (Rtrh)
      if(allocated(Jfh)) deallocate (Jfh)
      if(allocated(Jsh)) deallocate (Jsh)
      if(allocated(Jah)) deallocate (Jah)
      if(allocated(Jnh)) deallocate (Jnh)
      if(allocated(Jtsh)) deallocate (Jtsh)
      if(allocated(Jtrh)) deallocate (Jtrh)
      
!Because of symmetric nature of Rffr,Rssr,Raar,Rnnr, only left lower triangles
!of the matrice are stored.
          if(fftFlag/=1) then
              isize = 0
          endif
          
          allocate(gf(0,0),Lamdaf(0),Hfh(0,0),Hfh2(0,0),Hsh2(0,0))
          allocate(gs(0,0),Lamdas(0),Hsh(0,0))
          allocate(ga(0,0),Lamdaa(0),Hah(0,0))
          allocate(gn(0,0),Lamdan(0),Hnh(0,0))
          allocate(gts(0,0),Lamdats(0),Htsh(0,0))
          allocate(gtr(0,0),Lamdatr(0),Htrh(0,0))
          allocate(gp(0,0),Lamdap(0),Hph(0,0))
          if(fflag==1) then
              allocate(Rffr(isize))
              allocate(Rfh(nmat,maxnhwdata))
              allocate(Jfh(nmat,maxnhwdata))
              
              if(allocated(Jfh2)) deallocate (Jfh2)
              if(ERTflag==0) allocate(Jfh2(0,0))
              if(ERTflag==1) allocate(Jfh2(nmat,maxnhwdata))
          else
              allocate(Rffr(0))
              allocate(Rfh(0,0))
              allocate(Jfh(0,0))
          endif
          if(sflag==1) then
              allocate(Rssr(isize))
              allocate(Rsh(nmat,maxnhwdata))
              allocate(Jsh(nmat,maxnhwdata))
              
              if(allocated(Jsh2)) deallocate (Jsh2)
              if(ERTflag==0) allocate(Jsh2(0,0))
              if(ERTflag==1) allocate(Jsh2(nmat,maxnhwdata))
          else
              allocate(Rssr(0))
              allocate(Rsh(0,0))
              allocate(Jsh(0,0))
          endif
          if(aflag==1) then
              allocate(Raar(isize))
              allocate(Rah(nmat,maxnhwdata))
              allocate(Jah(nmat,maxnhwdata))
          else
              allocate(Raar(0))
              allocate(Rah(0,0))
              allocate(Jah(0,0))
          endif
          if(nflag==1) then
              allocate(Rnnr(isize))
              allocate(Rnh(nmat,maxnhwdata))
              allocate(Jnh(nmat,maxnhwdata))
          else
              allocate(Rnnr(0))
              allocate(Rnh(0,0))
              allocate(Jnh(0,0))
          endif
          if(tsflag==1) then
              allocate(Rtstsr(isize))
              allocate(Rtsh(nmat,maxnhwdata))
              allocate(Jtsh(nmat,maxnhwdata))
          else
              allocate(Rtstsr(0))
              allocate(Rtsh(0,0))
              allocate(Jtsh(0,0))
          endif
          if(trflag==1) then
              allocate(Rtrtrr(isize))
              allocate(Rtrh(nmat,maxnhwdata))
              allocate(Jtrh(nmat,maxnhwdata))
          else
              allocate(Rtrtrr(0))
              allocate(Rtrh(0,0))
              allocate(Jtrh(0,0))
          endif
      endif
      
!---------------------------------------------------------------------------
      ! Restart inversion with old estimated field estf and residual covariance Rffr.
      ! Create new folder for restart for GUI
      Restart_Flag=0 ! Restart_Flag: 0: Printout restart.dat binary file at the last iteration.
                     !               1: Printout at user specified and the last iteration.
                     !               2: Automatically copy necessary file and pritout to new folder.
      if(Restart_Flag>=2) then
        call restartbackup(filgrid,filprob,filnxy,filncn,
     &             filnbndy,filnbc,filnmat,filsource,
     &             filsim,filtime,filobwell,filsle,
     &             filprior,filehdata,
     &			filefdata,filMatElement,path_restart)
      endif
      write(nstr,'(A7)') trim(adjustl(Title(1)))
      if(trim(adjustl(nstr))=='RESTART' .or. 
     &   trim(adjustl(nstr))=='restart' .or. 
     &   trim(adjustl(nstr))=='Restart') then
        ! Store restart_niter
        nstr = trim(adjustl(Title(1)))
        read(nstr,'(7XI4)') restart_niter
        
        if(myrank==0) then
        write(string,'(A,I4,A)') 
     &  'Restart from iteration ',restart_niter,'.'
	  CALL PRINTMESSAGE(string)
        CALL PRINTMESSAGE_5(trim(adjustl(string)))
        write(string,'(A,A,A)') 
     &'Start read Rxxr and Estx from ',trim(adjustl(Title(1))),'.dat.'
	  CALL PRINTMESSAGE(string)
        CALL PRINTMESSAGE_5(trim(adjustl(string)))
        endif
        
        OPEN(21,FILE=trim(adjustl(Title(1)))//'.dat',form='binary')
          if(fflag==1) call ReadRestart_zone(Rffr,isize,Estf,nmat,21)
          if(sflag==1) call ReadRestart_zone(Rssr,isize,ests,nmat,21)
          if(aflag==1) call ReadRestart_zone(Raar,isize,Esta,nmat,21)
          if(nflag==1) call ReadRestart_zone(Rnnr,isize,estn,nmat,21)
          if(tsflag==1) 
     & call ReadRestart_zone(Rtstsr,isize,Estts,nmat,21)
          if(trflag==1) 
     & call ReadRestart_zone(Rtrtrr,isize,esttr,nmat,21)
          
          if(fflag==1) call InitRestart_zone
     & (Rffr,isize,nmat,var,Rffr_dia,initRffr_dia)
          if(sflag==1) call InitRestart_zone
     & (Rssr,isize,nmat,vars,Rssr_dia,initRssr_dia)
          if(aflag==1) call InitRestart_zone
     & (Raar,isize,nmat,vara,Raar_dia,initRaar_dia)
          if(nflag==1) call InitRestart_zone
     & (Rnnr,isize,nmat,varn,Rnnr_dia,initRnnr_dia)
          if(tsflag==1) call InitRestart_zone
     & (Rtstsr,isize,nmat,varts,Rtstsr_dia,initRtstsr_dia)
          if(trflag==1) call InitRestart_zone
     & (Rtrtrr,isize,nmat,vartr,Rtrtrr_dia,initRtrtrr_dia)
        if(pflag==1) call ReadRestart_zone(Rppr_node,Rppr_size,estp,
     &                                     nnode_pump*ntpump,21)
        close(21)
        
        pflag3=0
        pflag2=0
        pflag=0
        
        goto 336
      else
        restart_niter=0
      endif
      
!---------------------------------------------------------------------------
      ! Generate Rffr
      if(Covoption==1) then
      ! Generate g and lamda
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Construct parameter cov Rffr g and lamda')
      call printmessage_5('Construct parameter cov Rffr g and lamda')
          call cpu_time(time_start)
      endif
      !if(.false.) then
      if(.true.) then
          ! Generate g and lamda by the analytical solution
          
          ! Use other approach to evaluate whether it is irregular domain or not.
          irglr=.false.
          !if(x(nnode)/=maxval(x(:))) then
          !    irglr=.true.
          !endif
          !if(x(1)/=minval(x(:))) then
          !    irglr=.true.
          !endif
          open(31,file='grid_irr.dat')
          READ(31,*) i ! nmat
          close(31)
          if(i/=0) irglr=.true.
          
          !irglr=.true.        !!!!
          if(irglr) then
              if(myrank==0) then
                  call printmessage('Irregular domain')
                  call printmessage_5('Irregular domain')
              endif
              ! Irregular domain
              ! Generate irregular domain parameters
              call irregular(nkl,nmat,MatCenter,
     & fflag,gf,lamdaf,cx,cy,cz,var,model,
     & sflag,gs,lamdas,cxs,cys,czs,vars,
     & aflag,ga,lamdaa,cxa,cya,cza,vara,
     & nflag,gn,lamdan,cxn,cyn,czn,varn,
     & tsflag,gts,lamdats,cxts,cyts,czts,varts,
     & trflag,gtr,lamdatr,cxtr,cytr,cztr,vartr,
     & ModDims23,nprocs,myrank)
           
          else
              if(myrank==0) then
                  call printmessage('Brick domain')
                  call printmessage_5('Brick domain')
              endif
              ! Brick domain
              if(fflag==1) 
     & call CovariancePrimary7(gf,lamdaf,nkl,cx,cy,cz,var,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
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
       call CovariancePrimary7(gs,lamdas,nkl,cxs,cys,czs,vars,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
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
       call CovariancePrimary7(ga,lamdaa,nkl,cxa,cya,cza,vara,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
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
       call CovariancePrimary7(gn,lamdan,nkl,cxn,cyn,czn,varn,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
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
       call CovariancePrimary7(gts,lamdats,nkl,cxts,cyts,czts,varts,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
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
       call CovariancePrimary7(gtr,lamdatr,nkl,cxtr,cytr,cztr,vartr,
     & nnode,nmat,x,y,z,MatCenter,ModDims23,nprocs,myrank)
          endif
              endif
          
          ! Dr. Sun
          ! Now only 1-D steady
          if(pflag==1) then
              call CovariancePrimary9(gp,lamdap,nnode_pump*ntpump,
     & cxp,varp,node_to_be_est_pump,nnode_pump,x,nnode,nkl)
          endif
          
          endif

      
      else
          ! Generate g and lamda by SVD
          ! Allocate
		allocate(rffr2(nmat,nmat))
          allocate(tmp2(NMAT))
          allocate(g_full(nmat,nmat)) ! Engenvector
          allocate(Lamda_full(nmat)) ! Eigenvalue
          
      if(myrank==0) then
          call printmessage('Construct Cov')
          call printmessage_5('Construct Cov')
      endif
      do j=1,nmat
          xdl=MatCenter(j,2)
          ydl=MatCenter(j,3)
          zdl=MatCenter(j,4)
          do n=1,nmat
              xcen=MatCenter(n,2)
              ycen=MatCenter(n,3)
              zcen=MatCenter(n,4)
              
              if(ModDims23==2) zcen=zdl
		    Rffr2(n,j)=covmod_3D(xcen,xdl,ycen,ydl
     c               ,zcen,zdl,cx,cy,cz,var,model)
          enddo 
      enddo
       !open(31,file='Rffr.dat')
       !do i=1,nmat
       !    write(31,'(<nmat>(1xf15.8))') (Rffr2(i,j),j=1,nmat)
       !enddo
       !close(31)
       
          ! Eigenvalue decomposition
      if(myrank==0) then
          call printmessage('SVD')
          call printmessage_5('SVD')
      endif
      call dsvdcmp(Rffr2,nmat,nmat,nmat,nmat,lamda_full,g_full)
      ! Sort eigenvalue and eigenvector from large to small.
      if(myrank==0) then
          call printmessage('Sort')
          call printmessage_5('Sort')
      endif
      do j=1,100
      count=0
      do i=1,nkl-1
          if(lamda_full(i)<lamda_full(i+1)) then
              tmp=lamda_full(i)
              tmp2(:)=g_full(:,i)
              lamda_full(i)=lamda_full(i+1)
              g_full(:,i)=g_full(:,i+1)
              lamda_full(i+1)=tmp
              g_full(:,i+1)=tmp2(:)
              
              count=count+1
          endif
      enddo
      if(count==0) exit
      enddo
      
      lamdaf(:)=lamda_full(1:nkl)
      gf(:,:)=g_full(:,1:nkl)
          if(sflag==1) gs(:,:)=gf(:,:)
          if(sflag==1) lamdas(:)=lamdaf(:)
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank== 0) then
          call printmessage('Construct g and lamda done')
          call printmessage_5('Construct g and lamda done')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start),'sec'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      !open(31,file='gf.dat')
      !do i=1,nmat
      !    write(31,'(<nkl>(1xf15.8))') (gf(i,j),j=1,nkl)
      !enddo
      !close(31)
      !open(31,file='lamdaf.dat')
      !do i=1,nkl
      !    write(31,*) lamdaf(i)
      !enddo
      !close(31)
      
      elseif(Covoption==2) then
          
      if(myrank==0) then
          call cpu_time(time_start)
	    call printmessage('Start constructing Rff.')
	    call printmessage_5('Start constructing Rff.')
      endif
      if(ModDims23==2) call CovariancePrimary(x,y,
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
      if(ModDims23==3) call CovariancePrimary3D(x,y,z,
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
      if(fflag==1) initRffr_dia(:)=Rffr_dia(:)
      if(sflag==1) initRssr_dia(:)=Rssr_dia(:)
      if(aflag==1) initRaar_dia(:)=Raar_dia(:)
      if(nflag==1) initRnnr_dia(:)=Rnnr_dia(:)
      if(tsflag==1) initRtstsr_dia(:)=Rtstsr_dia(:)
      if(trflag==1) initRtrtrr_dia(:)=Rtrtrr_dia(:)
      if(pflag==1) initRppr_dia(:)=Rppr_dia(:)
      if(bchflag==1) initRoor_dia(:)=Roor_dia(:)
      
      !do i=1,nmat
      !    if(initk(i)>1000) Rffr(i*(i-1)/2+i)=1
      !enddo
      
    !      open(unit=61,file='O-Rffr.dat',STATUS = 'unknown')
    !      write(61,'(A)') 'title="  "'           
    !      write(61,'(A)') 'Variables="x","y","Cov. ln(K)"'
    !     call writeres_zone3(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    ! & Rffr,isize)
    !     close(61)
      
      if(myrank==0) then
          call cpu_time(time_end)
          write(string,*) 
     & 'Construct Rff Done.',(time_end-time_start),'secs'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      elseif(Covoption==3) then
      if(myrank==0) then
          write(string,*) 'No need to construct Rff'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      endif
!---------------------------------------------------------------------------
      ! Incorporate hard data
      if(Covoption==1) then
      call FirstCokrig8(nkl,nmat,nnode,x,y,z,
     & MatCenter,ferr,maxnd,model,
     & fflag,gf,lamdaf,estf,Rffr_dia,cx,cy,cz,var,nfdata,fdata,
     & sflag,gs,lamdas,ests,Rssr_dia,cxs,cys,czs,vars,nsdata,sdata,
     & ModDims23,nprocs,myrank)
      
         if(fflag==1) then
      if(allocated(tmp_SATK2)) deallocate (tmp_SATK2)
      allocate(tmp_SATK2(nmat,2))
      
          ! Update K
         do n=1,nmat
            satk_MatGrid(:,n) = exp(Estf(n)+log(SATK_MatGrid(:,n)))
         enddo
         do n=1,nelem
            MatGridNum = nodmat(n,9) ! 3-D
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
            satk(:,n)=satk_MatGrid(:,MatGridNum)
         enddo
         
          if(myrank==0) then
    !        call writeres_zone(x,y,nodmat,Estf,
    ! *nelem,nnode,1,isize,Rffr,Rssr,
    ! *0,fflag,ests,filefout,filesout,filesample,
    ! *hdata,hdata,maxnhwdata,0,0,
    ! *.false.,0,nmat,NNodeMat,NodMatMat,0)
        
            open(61,file='O-krigk.dat')
            write(61,'(A)') 'title="  "'           
            if(ModDims23==2) write(61,'(A)') 
     &'Variables="x","y","Pert. ln(K)","Var. ln(K)","K"'
            if(ModDims23==3) write(61,'(A)') 
     &'Variables="x","y","z","Pert. ln(K)","Var. ln(K)","K"'
      
            ! Material element.
    !        tmp_SATK2 = transpose(satk_MatGrid(:,:)) ! To avoid warning message.
    !        call writeres_zone2(x,y,nodmat,nelem,nnode,
    ! & nmat,NNodeMat,NodMatMat,1,0,61,0,
    ! & tmp_SATK2(:,1),Rffr_dia)
         
            ! Computational element.
            tmp_SATK2 = transpose(SATK(:,:)) ! To avoid warning message.
    !        call writeres_zone4(x,y,nodmat,nelem,nnode,
    ! & nelem,NodMatMat,1,0,61,0,
    ! & tmp_SATK2(:,1),Rffr_dia)
      if(ModDims23==2) call writeres_zone4(x,y,nodmat,nelem,nnode,
     & nelem,NodMatMat,1,0,61,0,
     & tmp_SATK2(:,1),Rffr_dia)
      if(ModDims23==3) call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & nmat,nnode,NodMatMat,1,0,61,0,
     & tmp_SATK2(:,1),Rffr_dia)
            close(61)
          endif
        endif
      elseif(Covoption==2) then
      tmp=maxnhwdata ! Use krig only.
      maxnhwdata=0 ! Use krig only.
      ! Solve K for each element using cokrig.
      if(myrank==0) call cpu_time(time_start)
      if(ModDims23==2) call cokrig1(x,y,
     c nodmat,nelem,nnode,ferr,iout,iter,porw,nsolver,
     c hdata,hdatait,herr,maxnhwdata,
     & printmessage,nmat,Rhh,
     & hflag,Rhhr,Rhhr_dia,esth,
     & MatCenter,NNodeMat,NodMatMat,
     & isize,fftFlag,ncompfft, 
     & fflag,Rfh,Estf,cx,cy,var,model,Rffr,Rffr_fft,Rffr_dia,
     % nfdata,lfdata,fdata,initk,
     & sflag,Rsh,ests,cxs,cys,vars,models,Rssr,Rssr_fft,Rssr_dia,
     % nsdata,lsdata,sdata,initss,
     & aflag,Rah,Esta,cxa,cya,vara,modela,Raar,Raar_fft,Raar_dia,
     % nadata,ladata,adata,inita,
     & nflag,Rnh,estn,cxn,cyn,varn,modeln,Rnnr,Rnnr_fft,Rnnr_dia,
     % nndata,lndata,vndata,initn,
     & tsflag,Rtsh,Estts,cxts,cyts,varts,modelts,Rtstsr,Rtstsr_fft,
     % Rtstsr_dia,ntsdata,ltsdata,tsdata,initts,
     & trflag,Rtrh,esttr,cxtr,cytr,vartr,modeltr,Rtrtrr,Rtrtrr_fft,
     % Rtrtrr_dia,ntrdata,ltrdata,trdata,inittr,
     & pflag,Rppr_node,Rppr_size,Rph_node,
     & cxp,cyp,varp,modelp,npdata,lpdata,pdata,pdata_In_pumpt,
     & estp,p_node,initp,ntpump,pumpt,ctp,pumptCenter,
     & nnode_pump,node_to_be_est_pump,
     & bchflag,Roor_node,Roor_size,Roh_node,
     & cxBCH,cyBCH,varBCH,modelBCH,nBCHdata,lBCHdata,BCHdata,
     & BCHdata_In_BCHt,estBCH,BCH_node,initBCH,ntBCH,BCHt,
     & ctBCH,BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & nprocs,myrank)
      if(ModDims23==3) call cokrig1_3D(x,y,z,
     c nodmat,nelem,nnode,ferr,iout,iter,porw,nsolver,
     c hdata,hdatait,herr,maxnhwdata,
     & printmessage,nmat,Rhh,
     & hflag,Rhhr,Rhhr_dia,esth,
     & MatCenter,NNodeMat,NodMatMat,
     & isize,fftFlag,ncompfft, 
     & fflag,Rfh,Estf,cx,cy,cz,var,model,Rffr,Rffr_fft,Rffr_dia,
     % nfdata,lfdata,fdata,initk,
     & sflag,Rsh,ests,cxs,cys,czs,vars,models,Rssr,Rssr_fft,Rssr_dia,
     % nsdata,lsdata,sdata,initss,
     & aflag,Rah,Esta,cxa,cya,cza,vara,modela,Raar,Raar_fft,Raar_dia,
     % nadata,ladata,adata,inita,
     & nflag,Rnh,estn,cxn,cyn,czn,varn,modeln,Rnnr,Rnnr_fft,Rnnr_dia,
     % nndata,lndata,vndata,initn,
     & tsflag,Rtsh,Estts,cxts,cyts,czts,varts,modelts,Rtstsr,Rtstsr_fft,
     % Rtstsr_dia,ntsdata,ltsdata,tsdata,initts,
     & trflag,Rtrh,esttr,cxtr,cytr,cztr,vartr,modeltr,Rtrtrr,Rtrtrr_fft,
     % Rtrtrr_dia,ntrdata,ltrdata,trdata,inittr,
     & nprocs,myrank)
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          !CALL PRINTMESSAGE('First cokriged estimates complete.')
          !CALL PRINTMESSAGE_5('First cokriged estimates complete.')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      maxnhwdata=tmp ! Use krig only.
          
      elseif(Covoption==3) then
          ! Need to modify cokrig1 for this option...
          ! Yu-Li 2026.09
      endif
      
!--------------------------------------------------------------------------- 
      ! Update h ! yu-li 2018.12.01
      ! Rhhr: error of the measurements
      ! Assign initial Rhhr
      if(hflag==1) then
          Rhhr(:,:)=0
          do i=1,maxnhwdata
              Rhhr(i,i)=varh
          enddo
      endif
      
!---------------------------------------------------------------------------      
      !iout=0 ! No printout Rxx, Jxx after here.
!---------------------------------------------------------------------------  
!*********************************************************************      
336   continue ! Restart inversion with old estimated field estf and residual covariance Rffr.
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) CALL PRINTMESSAGE('Begin iteration.')
      if(myrank==0) CALL PRINTMESSAGE_5('Begin iteration.')
      
      ! Backup Conditional Mean
        do i=1,nfdata
          initk(nint(fdata(i,1)))=fdata(i,2)
        enddo
        do i=1,nsdata
          initss(nint(sdata(i,1)))=sdata(i,2)
        enddo
        do i=1,nadata
          inita(nint(adata(i,1)))=adata(i,2)
        enddo
        do i=1,nndata
          initn(nint(vndata(i,1)))=vndata(i,2)
        enddo
        do i=1,ntsdata
          initts(nint(tsdata(i,1)))=tsdata(i,2)
        enddo
        do i=1,ntrdata
          inittr(nint(trdata(i,1)))=trdata(i,2)
        enddo
        do i=1,npdata
          initp((pdata_In_pumpt(i)-1)*nnode+pdata(i,1))=
     &    pdata(i,2)
        enddo
        do i=1,nBCHdata
          initBCH((BCHdata_In_BCHt(i)-1)*nnode+BCHdata(i,1))=
     &    BCHdata(i,2)
        enddo
      
      if(myrank==0) then
      if(iter==1) open(unit=98,file='O-criteria.dat')
      write(98,*) 'Title=""'
      write(98,'(a)',advance='no') 'Variables='
	write(98,'(23a)',advance='no') '"iter.",',
     & '"L2",','"L2<sub>avg</sub>",','"L2<sub>std</sub>",',
     & '"L2<sub>cor</sub>",',
     & '"L1",','"Loo",','"stabilizer",','"head_tol",',
     & '"k_tol",','"Var(lnK)",',
     & '"s_tol",','"Var(lnSs)",',
     & '"p_tol",','"Var(lnp)"',
     & '"a_tol",','"Var(lna)"',
     & '"n_tol",','"Var(lnn)"',
     & '"ts_tol",','"Var(lnts)"',
     & '"tr_tol",','"Var(lntr)"',
     & '"BCH_tol",','"Var(lnBCH)"'
      write(98,*)
      write(98,*) 'Zone T=""'
      close(98)
      endif
      
      ! Printout mean value
      if(myrank==0) then
          call printout_mean(Homoflag,niter,restart_niter,
     & nmat,isize,fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
     & nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia,
     & pflag,nnode,nnode_pump,ntpump,p_node,Rppr_dia)
      endif
      
      
      !open(7777,file='estppp.dat') !@#
!---------------------------------------------------------------------------	
	niter=niter+1        ! number of iteration.
!---------------------------------------------------------------------------	
      ! Different observed state variable type
      if(allocated(nhwdaet_sub)) deallocate(nhwdaet_sub)
      allocate(nhwdaet_sub(nctimes))
      werr_sub2(:)=werr
      !werr_sub2(1)=0.01 !~
      !werr_sub2(3)=10
      !werr_sub2(4)=10
      nobs=0
      do while(nobs<20)
          nobs=nobs+1
              if(nobs==1) then
                  sletype1='p'
                  sletype2='c' !~
              elseif(nobs==2) then
                  sletype1='q1'
                  sletype2='q2'
              elseif(nobs==3) then
                  sletype1='qq' !~
                  sletype2=''
              elseif(nobs==4) then
                  sletype1='w'
                  sletype2=''
              elseif(nobs==5) then
                  sletype1='cc' !~
                  sletype2=''
              elseif(nobs==6) then
                  sletype1='g'
                  sletype2=''
              else
                  sletype1=''
                  sletype2=''
              endif
              
              ! Pick up type
              ohisq_sub=ohisq(nobs)
              werr_sub=werr_sub2(nobs)
              devg_sub=devg(nobs)
              nrec_sub=nrec(nobs)
              
              j=0
              do i=1,maxnhwdata
                  !if(porw(i)==sletype1 .or. porw(i)==sletype2) then !~
                      j=j+1
                  !endif !~
              enddo
              maxnhwdata_sub=j
              
              if(allocated(hdata_sub)) deallocate(hdata_sub)
              if(allocated(hdatait_sub)) deallocate(hdatait_sub)
              allocate(hdata_sub(maxnhwdata_sub,2))
              allocate(hdatait_sub(maxnhwdata_sub))
              
              if(maxnhwdata_sub/=0) exit
      enddo
!---------------------------------------------------------------------------	
	do while(niter<=lastiter)  ! lastiter: maximum allowable number of iteration.
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          
          if(ModDims23==2) 
     & call UpdateParameter(nelem,nmat,nodmat,Kode,
     *hflag,Esth,inith,hdata,maxnhwdata,
     *fflag,Estf,initk,Rffr_dia,initRffr_dia,
     *sflag,ests,initss,Rssr_dia,initRssr_dia,
     *aflag,Esta,inita,Raar_dia,initRaar_dia,
     *nflag,estn,initn,Rnnr_dia,initRnnr_dia,
     *tsflag,Estts,initts,Rtstsr_dia,initRtstsr_dia,
     *trflag,esttr,inittr,Rtrtrr_dia,initRtrtrr_dia,
     *pflag,estp,initp,p_node,nnode,ntpump,nnode_pump,
     *node_to_be_est_pump,
     *bchflag,estBCH,initBCH,BCH_node,ntBCH,nnode_BCH,
     *node_to_be_est_BCH)
          if(ModDims23==3) 
     & call UpdateParameter_3D(nelem,nmat,nodmat,Kode,
     *hflag,Esth,inith,hdata,maxnhwdata,
     *fflag,Estf,initk,Rffr_dia,initRffr_dia,
     *sflag,ests,initss,Rssr_dia,initRssr_dia,
     *aflag,Esta,inita,Raar_dia,initRaar_dia,
     *nflag,estn,initn,Rnnr_dia,initRnnr_dia,
     *tsflag,Estts,initts,Rtstsr_dia,initRtstsr_dia,
     *trflag,esttr,inittr,Rtrtrr_dia,initRtrtrr_dia,
     *pflag,estp,initp,p_node,nnode,ntpump,nnode_pump,
     *node_to_be_est_pump,
     *bchflag,estBCH,initBCH,BCH_node,ntBCH,nnode_BCH,
     *node_to_be_est_BCH)
          
          ! Max K, Min K
          !do i=1,nmat
          !    if(SATK(1,i)>100000) then
          !        satk_MatGrid(1,i) = 100000
          !        satk_MatGrid(2,i) = 100000
          !        satk_MatGrid(3,i) = 100000
          !        satk(1,i) = 100000
          !        satk(2,i) = 100000
          !        satk(3,i) = 100000
          !    endif
          !    if(SATK(1,i)<0.00000001) then
          !        satk_MatGrid(1,i) = 0.00000001
          !        satk_MatGrid(2,i) = 0.00000001
          !       satk_MatGrid(3,i) = 0.00000001
          !       satk(1,i) = 0.00000001
          !        satk(2,i) = 0.00000001
          !        satk(3,i) = 0.00000001
          !    endif
          !enddo
      
          
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Start forward calculation.')
          call printmessage_5('Start forward calculation.')
          call cpu_time(time_start)
      endif
      
          if(ForParaFlag==0) then
              call para_range(1,nctimes,nprocs,myrank,istart,iend)
          else
              istart=1
              iend=nctimes
          endif
          do kct=istart,iend
		!do kct=1,nctimes
              
          ! ndb/nde: start/end column of Jfh, Rfh, Rhh, hdatait of each stress.
          ! Parallel forward
          ndb=1
          nhwdata=nhwdaet(1)
          nde=nhwdaet(1)
	    do i=2,kct
		  ndb=ndb+nhwdaet(i-1)
		  nhwdata=nhwdaet(i)
		  nde=nde+nhwdaet(i)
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
      
            if(PertAdj==1) then
              ! Parallel forward
              !if(rp==1) then
              do j=1,nfor
                do i=1,nnode
                  pms_all(i,j,kct)=pms(i,j)
                enddo
              enddo
              !endif
              if(rq1+rq2+rq3+rq+rc>0) then
              do i=1,maxnhwdaet
                  Q1ms_all(:,i,kct)=Q1ms(:,i)
                  Q2ms_all(:,i,kct)=Q2ms(:,i)
                  Q3ms_all(:,i,kct)=Q3ms(:,i)
              enddo
              endif
              if(rc==1) then
              do j=1,nfor
                do i=1,nnode
                  cms_all(i,j,kct)=cms(i,j)
                enddo
              enddo
              endif
              if(rc+rw>0) then
              do i=1,maxnhwdaet
                  tnms_all(:,i,kct)=tnms(:,i)
              enddo
              endif
              fortime_all(:,kct)=fortime(:)
              nfor_all(kct)=nfor
              do i=1,nnode
                  kode_all(i,kct)=kode(i)
              enddo
              do i=1,nnode
                  pmsic_all(i,kct)=pmsic(i) ! Initial and boundary conditions
              enddo
              if(kprob==3 .or. kprob==4) then
              do i=1,nnode
                  kodec_all(i,kct)=kodec(i)
              enddo
              do i=1,nnode
                  cmsic_all(i,kct)=cmsic(i) ! Initial and boundary conditions
              enddo
              endif
            endif
          enddo  ! End of do kct=1,nctimes
      if(myrank==0) then
          call printmessage('Forward complete')
          call printmessage_5('Forward complete')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
          
      if(myrank==0) then
          call printmessage('Start communication.')
          call printmessage_5('Start communication.')
          call cpu_time(time_start)
      endif
      if(ForParaFlag==0) then
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_hdatait(nprocs,hdatait,maxnhwdata,
     & nctimes,nhwdaet)
      if(PertAdj==1) then
          call SendInfo_r8_adj_f_AllObvwell(nprocs,pms_all,
     & nnode,nts_inv,nctimes,nctimes)
          if(rq1+rq2+rq3+rq+rc>0) then
          call SendInfo_r8_adj_f_AllObvwell(nprocs,Q1ms_all,
     & nnode,maxnhwdaet,nctimes,nctimes)
          call SendInfo_r8_adj_f_AllObvwell(nprocs,Q2ms_all,
     & nnode,maxnhwdaet,nctimes,nctimes)
          call SendInfo_r8_adj_f_AllObvwell(nprocs,Q3ms_all,
     & nnode,maxnhwdaet,nctimes,nctimes)
          endif
          if(rc==1) 
     & call SendInfo_r8_adj_f_AllObvwell(nprocs,cms_all,
     & nnode,nts_inv,nctimes,nctimes)
          if(rc+rw>0) 
     & call SendInfo_r8_adj_f_AllObvwell(nprocs,tnms_all,
     & nnode,maxnhwdaet,nctimes,nctimes)
          call SendInfo_r8_pms(nprocs,fortime_all,nts,
     & nctimes,nctimes)
          call SendInfo_i4_estf(nprocs,nfor_all,nctimes)
          call SendInfo_i4_pms(nprocs,kode_all,nnode,
     & nctimes,nctimes)
          call SendInfo_r8_pms(nprocs,pmsic_all,nnode,
     & nctimes,nctimes)
          if(kprob==3 .or. kprob==4) then
          call SendInfo_i4_pms(nprocs,kodec_all,nnode,
     & nctimes,nctimes)
          call SendInfo_r8_pms(nprocs,cmsic_all,nnode,
     & nctimes,nctimes)
          endif
      endif
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif
      if(myrank==0) then
          call printmessage('Communication complete')
          call printmessage_5('Communication complete')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start),'sec'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      
      !open(777,file='h_sim.dat')
      !do i=1,maxnhwdata
      !    write(777,*) hdatait(i)
      !enddo
      !close(777)
!---------------------------------------------------------------------------
      ! Different types of the observed state variable
              j=0
              do i=1,maxnhwdata
                  !if(porw(i)==sletype1 .or. porw(i)==sletype2) then !~
                      j=j+1
                      hdata_sub(j,1)=hdata(i,1)
                      hdata_sub(j,2)=hdata(i,2)
                      hdatait_sub(j)=hdatait(i)
                  !endif !~
              enddo
              
      ! Calculate L1, L2, Loo, and chisq.
      bigdif=0.0
      chisq_sub=0.
      L1=0.
      
      avg1=0
      avg2=0
              
      do i=1,maxnhwdata_sub
              dif=abs(hdata_sub(i,2)-hdatait_sub(i))
              L1 = L1 + dif
              chisq_sub=chisq_sub+dif*dif
              avg1=avg1+hdata_sub(i,2)
              avg2=avg2+hdatait_sub(i)
              if(dif.gt.bigdif) bigdif = dif
      enddo
	L1 = L1/maxnhwdata_sub
	L2 = chisq_sub/maxnhwdata_sub
      avg1=avg1/maxnhwdata_sub
      avg2=avg2/maxnhwdata_sub
      L2_avg = (avg1-avg2)**2
      
      std1=0
      std2=0
      do i=1,maxnhwdata_sub
              std1 = std1 + (hdata_sub(i,2) - avg1)**2
              std2 = std2 + (hdatait_sub(i) - avg2)**2
      enddo
      std1 = sqrt(std1/maxnhwdata_sub)
      std2 = sqrt(std2/maxnhwdata_sub)
      L2_std = (std1-std2)**2
      !L2_cor = 2*std1*std2*(1-corr)
      L2_cor = L2 - L2_avg - L2_std
!---------------------------------------------------------------------------
        ! Calculate K and Ss spatial variance in nature log scale.
          evar=1.0
		if(fflag==1) call stats_zone(evar,1,nmat)
          evars=1.0
		if(sflag==1) call stats_zone(evars,2,nmat)
          evara=1.0
		if(aflag==1) call stats_zone(evara,3,nmat)
          evarn=1.0
		if(nflag==1) call stats_zone(evarn,4,nmat)
          evarts=1.0
		if(tsflag==1) call stats_zone(evarts,5,nmat)
          evartr=1.0
		if(trflag==1) call stats_zone(evartr,6,nmat)
          evarp=1.0
          if(pflag==1 .or. pflag2==1 .or. pflag3==1) 
     & call stats(evarp,p_node,nnode*ntpump)
          evarBCH=1.0
          if(bchflag==1) call stats(evarBCH,BCH_node,nnode*ntBCH)
      
!---------------------------------------------------------------------------
      if(myrank==0) then 
          ! Printout criteria at each iteration.
          diflh=abs(bigdif-psad)
          call printout_criteria(nobs,chisq,ohisq,niter,restart_niter,
     & diflh,L1,L2,L2_avg,L2_std,L2_cor,bigdif,werr_sub,
     & fflag,tol1,tol2,evar,pvar,
     & sflag,tols1,tols2,evars,pvars,
     & aflag,tola1,tola2,evara,pvara,
     & nflag,toln1,toln2,evarn,pvarn,
     & tsflag,tolts1,tolts2,evarts,pvarts,
     & trflag,toltr1,toltr2,evartr,pvartr,
     & pflag,pflag2,pflag3,
     & tolp1,tolp2,evarp,pvarp,
     & bchflag,tolBCH1,tolBCH2,evarBCH,pvarBCH)
   !       call printout_criteria_paraview(
   !  & nobs,chisq,ohisq,niter,restart_niter,
   !  & diflh,L1,L2,L2_avg,L2_std,L2_cor,bigdif,werr_sub,
   !  & fflag,tol1,tol2,evar,pvar,
   !  & sflag,tols1,tols2,evars,pvars,
   !  & aflag,tola1,tola2,evara,pvara,
   !  & nflag,toln1,toln2,evarn,pvarn,
   !  & tsflag,tolts1,tolts2,evarts,pvarts,
   !  & trflag,toltr1,toltr2,evartr,pvartr,
   !  & pflag,pflag2,pflag3,
   !  & tolp1,tolp2,evarp,pvarp,
   !  & bchflag,tolBCH1,tolBCH2,evarBCH,pvarBCH)
	endif
!---------------------------------------------------------------------------
      if(myrank==0) then 
		WRITE (string,'(a,f16.8,f16.8)') 
     &        'Estimated K and Ss spatial variances',evar,evars
		CALL PRINTMESSAGE(trim(adjustl(string)))
          WRITE (string,'(a,f20.12,a,i4)')
     & 'Max. Absolute Head Diff. = ',bigdif,
     & ' at iteration number ',niter+restart_niter
		CALL PRINTMESSAGE(trim(adjustl(string)))
          CALL PRINTMESSAGE_5(trim(adjustl(string)))
		
		WRITE (string,'(a)') 
     & 'Max. Absolute Head Diff. between two iter. = '
          CALL PRINTMESSAGE(trim(adjustl(string)))
          WRITE (string,'(f20.12,a,i4)') 
     & diflh,' at iteration number ',niter+restart_niter
		CALL PRINTMESSAGE(trim(adjustl(string)))
          call PrintMessage('')
          call PrintMessage_5('')
	endif
      
!--------------------------------------------------------------------------- 
      ! If chisq > ohisq

      if(L2/=L2) chisq_sub=999999 ! NAN
      if(L2>10**13) chisq_sub=999999 ! Infinite
      !if(chisq_sub>=ohisq_sub .and. niter/=1) then
      if(chisq_sub>=ohisq_sub*1 .and. niter/=1) then
    !  if((chisq(1)>=ohisq(1) .and. chisq(2)>=ohisq(2) .and.  
    ! & chisq(3)>=ohisq(3) .and. chisq(4)>=ohisq(4) .and. 
    ! & chisq(5)>=ohisq(5)) .and. niter/=1) then
    !  if((chisq(1)>=ohisq(1) .or. chisq(2)>=ohisq(2) .or.  
    ! & chisq(3)>=ohisq(3) .or. chisq(4)>=ohisq(4) .or. 
    ! & chisq(5)>=ohisq(5)) .and. niter/=1) then
    !  if((chisq(1)>ohisq(1) .and. chisq(2)>ohisq(2) .and.  
    ! & chisq(3)>ohisq(3) .and. chisq(4)>ohisq(4) .and. 
    ! & chisq(5)>ohisq(5) .and. niter/=1) .or.
    ! & (chisq(1)>=ohisq(1) .and. chisq(2)>=ohisq(2) .and.  
    ! & chisq(3)>=ohisq(3) .and. chisq(4)>=ohisq(4) .and. 
    ! & chisq(5)>=ohisq(5) .and. niter/=1 .and. HomoFlag==1)) then
          ! No converge
          call BackupConverge_fft(ohisq_sub,ohisq_sub,pvar,pvar,
     & pvars,pvars,pvara,pvara,pvarn,pvarn,pvarts,pvarts,pvartr,pvartr,
     & pvarp,pvarp,pvarBCH,pvarBCH,psad,psad,
    ! & hdatait,backhdatait,maxnhwdata,
     & hdatait_sub,backhdatait,maxnhwdata_sub,
     & hflag,esth,oldEsth,Rhhr,oldRhhr,
     & nmat,isize,ncompfft,
     & fflag,Estf,oldEstf,Rffr,oldRffr,Rffr_fft,oldRffr_fft,
     & sflag,ests,oldests,Rssr,oldRssr,Rssr_fft,oldRssr_fft,
     & aflag,Esta,oldEsta,Raar,oldRaar,Raar_fft,oldRaar_fft,
     & nflag,estn,oldestn,Rnnr,oldRnnr,Rnnr_fft,oldRnnr_fft,
     & tsflag,Estts,oldEstts,Rtstsr,oldRtstsr,Rtstsr_fft,oldRtstsr_fft,
     & trflag,esttr,oldesttr,Rtrtrr,oldRtrtrr,Rtrtrr_fft,oldRtrtrr_fft,
     & pflag,pflag2,pflag3,estp,oldestp,Rppr_node,oldRppr,nnode_pump,
     & ntpump,Rppr_size,
     & bchflag,estBCH,oldestBCH,Roor_node,oldRoor,nnode_BCH,
     & ntBCH,Roor_size)
          
          !werr_sub=werr_sub*10. ! Use larger stablizer to try smaller adjustment.
          werr_sub=werr_sub*2. ! Use larger stablizer to try smaller adjustment.
          nrec_sub=nrec_sub+1
          if(nrec_sub>20) exit ! Diverge, stop SLE. !~
          !if(nrec_sub>20) goto 675 ! Diverge, stop SLE. !~
          devg_sub=.false. ! Once diverge, stop reduce werr.
          goto 302 ! Do cokrig2 again using larger stablizer.
      else
          ! Converge
          if(devg_sub) werr_sub=werr_sub/3.16
          nrec_sub=0
      endif
      
!---------------------------------------------------------------------------
      ! Update residual cov
      if(niter/=1) then
      if(Covoption==1) then
      ! Update g, lamda
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Update g and lamda')
          call printmessage_5('Update g and lamda')
          call cpu_time(time_start)
      endif
      call SuccCokrig9(nkl,nmat,maxnhwdata,
     & MethodFlag,L,aQR,cQR,
     * nprocs,myrank,
     & fflag,gf,lamdaf,Hfh,Rffr_dia,
     & sflag,gs,lamdas,Hsh,Rssr_dia,
     & aflag,ga,lamdaa,Hah,Raar_dia,
     & nflag,gn,lamdan,Hnh,Rnnr_dia,
     & tsflag,gts,lamdats,Htsh,Rtstsr_dia,
     & trflag,gtr,lamdatr,Htrh,Rtrtrr_dia,
     & pflag,gp,lamdap,Hph,Rppr_dia,nnode_pump,ntpump)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank== 0) then
          call printmessage('Update g and lamda done')
          call printmessage_5('Update g and lamda done')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start),'sec'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      elseif(Covoption==2) then
      ! Update Rffr
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Update Rffr')
          call printmessage_5('Update Rffr')
          call cpu_time(time_start)
      endif
      call SuccCokrig10(nkl,nmat,maxnhwdata,
     & MethodFlag,L,aQR,cQR,
     * nprocs,myrank,
     & isize,
     & fflag,Rfh,Rffr,Rffr_dia,
     & sflag,Rsh,Rssr,Rssr_dia,
     & aflag,Rah,Raar,Raar_dia,
     & nflag,Rnh,Rnnr,Rnnr_dia,
     & tsflag,Rtsh,Rtstsr,Rtstsr_dia,
     & trflag,Rtrh,Rtrtrr,Rtrtrr_dia)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank== 0) then
          call printmessage('Update Rffr done')
          call printmessage_5('Update Rffr done')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start),'sec'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
          
      elseif(Covoption==3) then
          
      endif
      endif
      
      ! Printout Rffr
      !if(fflag==1) call printRffr(Rffr,'Rff',niter,nmat,isize,9473)
      !if(sflag==1) call printRffr(Rssr,'Rss',niter,nmat,isize,9474)
      
!---------------------------------------------------------------------------
	! Backup for chisq < ohisq condition.
      ! Backup if converge.
      call BackupConverge_fft(ohisq_sub,chisq_sub,pvar,evar,
     & pvars,evars,pvara,evara,pvarn,evarn,pvarts,evarts,pvartr,evartr,
     & pvarp,evarp,pvarBCH,evarBCH,psad,bigdif,
    ! & backhdatait,hdatait,maxnhwdata,
     & backhdatait,hdatait_sub,maxnhwdata_sub,
     & hflag,oldEsth,esth,oldRhhr,Rhhr,
     & nmat,isize,ncompfft,
     & fflag,oldEstf,Estf,oldRffr,Rffr,oldRffr_fft,Rffr_fft,
     & sflag,oldests,ests,oldRssr,Rssr,oldRssr_fft,Rssr_fft,
     & aflag,oldEsta,Esta,oldRaar,Raar,oldRaar_fft,Raar_fft,
     & nflag,oldestn,estn,oldRnnr,Rnnr,oldRnnr_fft,Rnnr_fft,
     & tsflag,oldEstts,Estts,oldRtstsr,Rtstsr,oldRtstsr_fft,Rtstsr_fft,
     & trflag,oldesttr,esttr,oldRtrtrr,Rtrtrr,oldRtrtrr_fft,Rtrtrr_fft,
     & pflag,pflag2,pflag3,oldestp,estp,oldRppr,Rppr_node,nnode_pump,
     & ntpump,Rppr_size,
     & bchflag,oldestBCH,estBCH,oldRoor,Roor_node,nnode_BCH,
     & ntBCH,Roor_size)
      
!--------------------------------------------------------------------------- 
      ! Check negative head, NAN, or Infinite.
    !  if(myrank==0) 
    ! &call Check_Unreasonalbe_Value(pms_all,nnode,nmat,printmessage,
    ! & fflag,sflag,aflag,nflag,tsflag,trflag,nts_inv,nfor,nctimes)

!---------------------------------------------------------------------------
      if(myrank==0) then
    !  ! Print hout.dat, kout.dat, sout.dat at the current iteration.
    !  !       head      K        Ss 
    !  call writeres_zone(x,y,nodmat,Estf,
    ! *nelem,nnode,1,isize,Rffr,Rssr,
    ! *sflag,fflag,ests,filfout,filsout,filhout,hdatait,hdata,
    ! *maxnhwdata,ihead,kfltyp,.true.,niter,nmat,NNodeMat,
    ! &NodMatMat,restart_niter)
      
          ! Printout mean value
          call printout_mean(Homoflag,niter,restart_niter,
     & nmat,isize,fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
     & nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia,
     & pflag,nnode,nnode_pump,ntpump,p_node,Rppr_dia)
!---------------------------------------------------------------------------
        ! Printout estimated K and Ss field.	
        ! Rffr: The residual covarance of estiamted f.
            if(ModDims23==2) 
     &      call Printout_Est_Field(x,y,nodmat,
     & nelem,nnode,oldnmat,NNodeMat,NodMatMat,niter,restart_niter,
     & HomoFlag,oldnmat,isize,
     * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
     * nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
    !        if(ModDims23==2) 
    ! &      call Printout_Est_Field_paraview(x,y,nodmat,nodel,locate,
    ! & nelem,nnode,oldnmat,NNodeMat,NodMatMat,niter,restart_niter,
    ! & HomoFlag,oldnmat,isize,
    ! * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
    ! * nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
            if(ModDims23==3) 
     &      call Printout_Est_Field_3D(x,y,z,nodmat,
     & nelem,nnode,oldnmat,NNodeMat,NodMatMat,niter,restart_niter,
     & HomoFlag,oldnmat,isize,
     * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
     * nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
        
        ! Printout estimated pumping rate field
      if(ModDims23==2) then
        if(pflag==1 .or. pflag2==1 .or. pflag3==1) then
          if(niter<=1) then
            open(unit=61,file='O-pestimate.dat')
          else
            open(unit=61,file='O-pestimate.dat',ACCESS='APPEND')
          endif
          if(ntpump==1) then
            call writeres_node2(niter,nnode,nelem,nodmat,x,
     &y,p_node,Rppr_dia,nnode_pump,node_to_be_est_pump,
     &61,restart_niter)
          else
            call writeres_node_3d(niter,nnode,nelem,nodmat,x,
     &y,p_node,Rppr_node,Rppr_size,ntpump,pumpt,
     &nnode_pump,node_to_be_est_pump,61,restart_niter)
         endif
          close(61)
        endif
        
        ! Printout estimated boundary head field
        if(bchflag==1) then
          if(niter<=1) then
            open(unit=61,file='O-bchestimate.dat')
          else
            open(unit=61,file='O-bchestimate.dat',ACCESS='APPEND')
          endif
          if(ntbch==1) then
            call writeres_node(niter,nnode,nelem,nodmat,x,
     &y,bch_node,Roor_node,nnode_bch,node_to_be_est_bch,
     &Roor_size,61,restart_niter)
          else
            call writeres_node_3d(niter,nnode,nelem,nodmat,x,
     &y,bch_node,Roor_node,Roor_size,ntbch,bcht,
     &nnode_bch,node_to_be_est_bch,61,restart_niter)
         endif
          close(61)
        endif
      endif
        
        ! Printout head scatter plot at each iteration.
        call printout_h_scatter_plot(niter,ihead,kfltyp,
     &maxnhwdata,hdata,hdatait,L1,L2,L2_avg,L2_std,L2_cor,
     &z,nnode,restart_niter,porw,nhwdaet,nctimes,ModDims23)
    !    call printout_h_scatter_plot_paraview(niter,ihead,kfltyp,
    ! &maxnhwdata,hdata,hdatait,L1,L2,L2_avg,L2_std,L2_cor,
    ! &z,nnode,restart_niter,porw,nhwdaet,nctimes)
      
          ! Printout K scatter plot at each iteration.
          if(fflag==1) then
            ! Material element.
            if(allocated(tmp_SATK)) deallocate (tmp_SATK)
            allocate (tmp_SATK(nmat,2))
            tmp_SATK = transpose(SATK_MatGrid(:,:)) ! To avoid warning message.
            
            call printout_f_scatter_plot(niter,nmat,nnode,tmp_SATK(:,1),
     *      1,ntpump,pumpt,restart_niter,ModDims23)
    !        call printout_f_scatter_plot_paraview(niter,nmat,nnode,
    ! *      tmp_SATK(:,1),1,ntpump,pumpt,restart_niter,ModDims23)
            
            ! Computational element.
    !        if(allocated(tmp_SATK)) deallocate (tmp_SATK)
    !        allocate (tmp_SATK(nelem,3))
    !        tmp_SATK = transpose(SATK(:,:)) ! To avoid warning message.
    !        
    !        call printout_f_scatter_plot(niter,nelem,nnode,
    ! *      tmp_SATK(:,1),1,ntpump,pumpt,restart_niter,ModDims23)
          endif
          
          ! Diffusivity
          if(fflag==1) then
            ! Material element.
    !        if(allocated(tmp_SATK)) deallocate (tmp_SATK)
    !        allocate (tmp_SATK(nmat,2))
    !        tmp_SATK = transpose(SATK_MatGrid(:,:)) ! To avoid warning message.
    !        do i=1,nmat
    !          tmp_SATK(i,1)=tmp_SATK(i,1)/SS_MatGrid(i)
    !          tmp_SATK(i,2)=tmp_SATK(i,2)/SS_MatGrid(i)
    !        enddo
    !        
    !        call printout_f_scatter_plot(niter,nmat,nnode,tmp_SATK(:,1),
    ! *      8,ntpump,pumpt,restart_niter,ModDims23)
            
            ! Computational element.
            if(allocated(tmp_SATK)) deallocate (tmp_SATK)
            if(ModDims23==2) allocate (tmp_SATK(nelem,2))
            if(ModDims23==3) allocate (tmp_SATK(nelem,3))
            tmp_SATK = transpose(SATK(:,:)) ! To avoid warning message.
            do i=1,nelem
              tmp_SATK(i,1)=tmp_SATK(i,1)/SS(i)
              !tmp_SATK(i,2)=tmp_SATK(i,2)/SS(i)
            enddo
            
            call printout_f_scatter_plot(niter,nelem,nnode,
     *      tmp_SATK(:,1),8,ntpump,pumpt,restart_niter,ModDims23)
          endif
          
          if(sflag==1) then
            ! Material element.
            call printout_f_scatter_plot(niter,nmat,nnode,SS_MatGrid(:),
     *      2,ntpump,pumpt,restart_niter,ModDims23)
    !        call printout_f_scatter_plot_paraview(niter,nmat,nnode,
    ! *      SS_MatGrid(:),2,ntpump,pumpt,restart_niter,ModDims23)
            
            ! Computational element.
    !        call printout_f_scatter_plot(niter,nelem,nnode,SS(:),
    ! *      2,ntpump,pumpt,restart_niter,ModDims23)
          endif
          
          if(tsflag==1) then
            ! Material element.
            call printout_f_scatter_plot(niter,nmat,nnode,
     *      WCS_MatGrid(:),5,ntpump,pumpt,restart_niter,ModDims23)
            ! Computational element.
    !        call printout_f_scatter_plot(niter,nelem,nnode,WCS(:),
    ! *      2,ntpump,pumpt,restart_niter,ModDims23)
          endif
          
          if(pflag==1 .or. pflag2==1 .or. pflag3==1) then
            call printout_f_scatter_plot(niter,nnode*ntpump,nnode,
     *      p_node(:),7,ntpump,pumpt,restart_niter,ModDims23)
          endif
          
          if(bchflag==1) then
            call printout_f_scatter_plot(niter,nnode*ntBCH,nnode,
     *      BCH_node(:),9,ntBCH,BCHt,restart_niter,ModDims23)
          endif

!---------------------------------------------------------------------------
          !! Restart
          if(Restart_Flag>=1) then
            if(nmat<=500) then
              WriteOption=5
            elseif(nmat<=1000) then
              WriteOption=3
            elseif(nmat<=3000) then
              WriteOption=2
            else
              WriteOption=1
            endif
            !! Write out based on the writeoption. For instance, writeoption=3
            !! means writing out for every 3 iterations.
            if(abs(mod(niter,WriteOption))<0.001) then
              write(nstr,*) niter
              OPEN(21,FILE='Restart'//trim(adjustl(nstr))//'.dat',
     &             form='binary')
        if(fflag==1) call WriteRestart_zone(Rffr,isize,Estf,nmat,21)
        if(sflag==1) call WriteRestart_zone(Rssr,isize,ests,nmat,21)
        if(aflag==1) call WriteRestart_zone(Raar,isize,Esta,nmat,21)
        if(nflag==1) call WriteRestart_zone(Rnnr,isize,estn,nmat,21)
        if(tsflag==1) call WriteRestart_zone(Rtstsr,isize,Estts,nmat,21)
        if(trflag==1) call WriteRestart_zone(Rtrtrr,isize,esttr,nmat,21)
        if(pflag==1) call WriteRestart_zone(Rppr_node,Rppr_size,estp,
     &                                     nnode_pump*ntpump,21)
              close(21)
            endif
          endif
      
      endif ! End of if(myrank==0) then
!---------------------------------------------------------------------------        	
	! Check whether converge or not.
		if( (fflag/=1 .or. ((tol1.lt.tolv) .and. (tol2.lt.tolv)))
     &  .and. (sflag/=1 .or. ((tols1.lt.tolv) .and. (tols2.lt.tolv)))
     &  .and. (aflag/=1 .or. ((tola1.lt.tolv) .and. (tola2.lt.tolv)))
     &  .and. (nflag/=1 .or. ((toln1.lt.tolv) .and. (toln2.lt.tolv)))
     &  .and. (tsflag/=1 .or. ((tolts1.lt.tolv) .and. (tolts2.lt.tolv)))
     &  .and. (trflag/=1 .or. ((toltr1.lt.tolv) .and. (toltr2.lt.tolv)))
     &  .and. (pflag/=1 .or. ((tolp1.lt.tolv) .and. (tolp2.lt.tolv)))
    ! &  .and. (pflag3/=1 .or. ((tolp1.lt.tolv) .and. (tolp2.lt.tolv)))) 
     &  .and. (pflag3/=1 .or. L2<0.00001)
     &  .and. (bchflag/=1 .or. ((tolBCH1.lt.tolv) 
     &  .and. (tolBCH2.lt.tolv)))) exit
          
          ! Turn off when doing error free case.
          !if(nobs==1 .and. L2<0.00000001) exit ! head
          !if(nobs==2 .and. L2<0.000000000001) exit ! flux
          !if(nobs>=3 .and. L2<0.00000001) exit
          !if(L2/=L2) exit ! NAN
          !if(L2>10**13) exit ! Infinite
	
!---------------------------------------------------------------------------
       !niter=niter+1
!---------------------------------------------------------------------------
          ! Different observed state variable type
          ! Backup
          ohisq(nobs)=ohisq_sub
          werr_sub2(nobs)=werr_sub
          devg(nobs)=devg_sub
675       continue
          nrec(nobs)=nrec_sub
          
          ! Diverge, stop SLE.
          j=0
          do i=1,20
              if(nrec(i)>5) j=j+1
              !if(nrec(i)>10) j=j+1
          enddo
          if(j>=5) exit
          
          do while(nobs<20)
              !if(nrec(1)<=3 .and. niter/=1) then
              !    nobs=1
              !elseif(nrec(2)<=3 .and. niter/=1) then
              !    nobs=2
              !else
                  nobs=nobs+1
              !endif
              if(nobs==2) then !~
                  nobs=1
                  niter=niter+1
              endif
              if(nobs==1) then
                  sletype1='p'
                  sletype2='c' !~
              elseif(nobs==2) then
                  sletype1='q1'
                  sletype2='q2'
              elseif(nobs==3) then
                  sletype1='qq' !~
                  sletype2=''
              elseif(nobs==4) then
                  sletype1='w'
                  sletype2=''
              elseif(nobs==5) then
                  sletype1='cc' !~
                  sletype2=''
              elseif(nobs==6) then
                  sletype1='g'
                  sletype2=''
              else
                  sletype1=''
                  sletype2=''
              endif
              
              j=0
              do i=1,maxnhwdata
                  !if(porw(i)==sletype1 .or. porw(i)==sletype2) then !~
                      j=j+1
                  !endif !~
              enddo
              maxnhwdata_sub=j
              
              if(maxnhwdata_sub/=0) exit
              if(maxnhwdata_sub==0) nrec(nobs)=999
          enddo
          if(myrank==0) write(*,*) 'Utilize ',sletype1,' ',sletype2
          
              ! Pick up type
              ohisq_sub=ohisq(nobs)
              werr_sub=werr_sub2(nobs)
              devg_sub=devg(nobs)
              nrec_sub=nrec(nobs)
              
              if(allocated(hdata_sub)) deallocate(hdata_sub)
              if(allocated(hdatait_sub)) deallocate(hdatait_sub)
              if(allocated(Rhh)) deallocate(Rhh)
              if(allocated(timehdata_sub)) deallocate(timehdata_sub)
              if(allocated(porw_sub)) deallocate(porw_sub)
              allocate(hdata_sub(maxnhwdata_sub,2))
              allocate(hdatait_sub(maxnhwdata_sub))
              allocate(Rhh(maxnhwdata_sub,maxnhwdata_sub))
              allocate(timehdata_sub(maxnhwdata_sub))
              allocate(porw_sub(maxnhwdata_sub))
              j=0
              do i=1,maxnhwdata
                  !if(porw(i)==sletype1 .or. porw(i)==sletype2) then !~
                      j=j+1
                      timehdata_sub(j)=timehdata(i)
                      hdata_sub(j,1)=hdata(i,1)
                      hdata_sub(j,2)=hdata(i,2)
                      porw_sub(j)=porw(i)
                      hdatait_sub(j)=hdatait(i)
                      !backhdatait_sub(j)=backhdatait(i)
                  !endif !~
              enddo
              
              nhwdaet_sub(:)=0
              k=0
              do i=1,nctimes
                  do j=1,nhwdaet(i)
                      k=k+1
                      !if(porw(k)==sletype1 .or. porw(i)==sletype2) then
                          nhwdaet_sub(i)=nhwdaet_sub(i)+1
                      !endif
                  enddo
              enddo
              
              j=0
              do i=1,nObvWellAdj
                  if(ObvWellAdjporw(i)==sletype1 .or. 
     & ObvWellAdjporw(i)==sletype2) then
                      j=j+1
                  endif
              enddo
              nObvWellAdj_sub=j
              
      if(allocated(ObvWellAdj_sub)) deallocate(ObvWellAdj_sub)
      if(allocated(ObvWellAdjTime_sub)) deallocate(ObvWellAdjTime_sub)
      if(allocated(ObvWellAdjporw_sub)) deallocate(ObvWellAdjporw_sub)
      allocate(ObvWellAdj_sub(nObvWellAdj_sub))
      allocate(ObvWellAdjTime_sub(nObvWellAdj_sub))
      allocate(ObvWellAdjporw_sub(nObvWellAdj_sub))
              j=0
              do i=1,nObvWellAdj
                  if(ObvWellAdjporw(i)==sletype1 .or. 
     & ObvWellAdjporw(i)==sletype2) then
                      j=j+1
                      ObvWellAdj_sub(j)=ObvWellAdj(i)
                      ObvWellAdjTime_sub(j)=ObvWellAdjTime(i)
                      ObvWellAdjporw_sub(j)=ObvWellAdjporw(i)
                  endif
              enddo
              
      if(allocated(ObvWellAdjTimeAll_sub)) 
     & deallocate(ObvWellAdjTimeAll_sub)
      allocate(ObvWellAdjTimeAll_sub(maxnhwdata_sub,nObvWellAdj_sub))
              ObvWellAdjTimeAll_sub(:,:)=-1
              
              if(ERTflag==0) then
              do k=1,nObvWellAdj_sub
                  i=0
                  do j=1,maxnhwdata_sub
                      if(hdata_sub(j,1)==ObvWellAdj_sub(k) .and.
     &           porw_sub(j)==ObvWellAdjporw_sub(k)) then
                          call sorttime(timehdata_sub(j),
     & ObvWellAdjTimeAll_sub(:,k),i,maxnhwdata_sub)
                      endif
                  enddo
              enddo
              elseif(ERTflag==1) then
              do k=1,nObvWellAdj_sub
                  i=0
                  do j=1,maxnhwdata_sub
                      if(dipole(j,1)==ObvWellAdj_sub(k) .and.
     &           porw_sub(j)==ObvWellAdjporw_sub(k)) then
                          call sorttime(timehdata_sub(j),
     & ObvWellAdjTimeAll_sub(:,k),i,maxnhwdata_sub)
                      endif
                  enddo
              enddo
              do k=1,nObvWellAdj_sub
                  i=0
                  do j=1,maxnhwdata_sub
                      if(dipole(j,2)==ObvWellAdj_sub(k) .and.
     &           porw_sub(j)==ObvWellAdjporw_sub(k)) then
                          call sorttime(timehdata_sub(j),
     & ObvWellAdjTimeAll_sub(:,k),i,maxnhwdata_sub)
                      endif
                  enddo
              enddo
              endif
!---------------------------------------------------------------------------	
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Start SensiH.')
          call printmessage_5('Start SensiH.')
          call cpu_time(time_start)
      endif
      if(PertAdj==1) goto 454
      !delta=delta/minval(gf(:,:))
      call SensiH(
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
      
      ! Convert to sensivity
    !  if(fflag==1) call HtoJ(nkl,maxnhwdata,nmat,
    ! & Hfh,Jfh,gf,lamdaf,nprocs,myrank)
    !  if(sflag==1) call HtoJ(nkl,maxnhwdata,nmat,
    ! & Hsh,Jsh,gs,lamdas,nprocs,myrank)
      
    !  open(777,file='Jfh_pert.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdata>(2XF19.13))') 
    ! & (Jfh(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
      
      goto 676
454   continue
    !  if(fflag/=1 .and. sflag/=1 .and. 
    ! &     aflag/=1 .and. nflag/=1 .and. niter>2) goto 676
      ! Calculate sensitivity Jfh, Jsh using adjoint method.
      SatAdjDoneFlag=0
      ! Now is parallel at nhwdata in single stress.
      if(ERTflag==1) hdata_sub(:,1)=dipole(:,1)
      do kct=1,nctimes
          ! Parallel forward
          ! ndb/nde: start/end column of Jfh, Rfh, Rhh, hdatait of each stress.
          ndb=1
          nhwdata=nhwdaet_sub(1)
          nde=nhwdaet_sub(1)
	    do i=2,kct
		  ndb=ndb+nhwdaet_sub(i-1)
		  nhwdata=nhwdaet_sub(i)
		  nde=nde+nhwdaet_sub(i)
          enddo
          nfor=nfor_all(kct)
          !if(rp==1) then
          do j=1,nfor
            do i=1,nnode
              pms(i,j)=pms_all(i,j,kct)
            enddo
          enddo
          !endif
          if(rq1+rq2+rq3+rq+rc>0) then
          do i=1,maxnhwdaet
              Q1ms(:,i)=Q1ms_all(:,i,kct)
              Q2ms(:,i)=Q2ms_all(:,i,kct)
              Q3ms(:,i)=Q3ms_all(:,i,kct)
          enddo
          endif
          if(rc==1) then
          do j=1,nfor
            do i=1,nnode
              cms(i,j)=cms_all(i,j,kct)
            enddo
          enddo
          endif
          if(rc+rw>0) then
          do i=1,maxnhwdaet
              tnms(:,i)=tnms_all(:,i,kct)
          enddo
          endif
          fortime(:)=fortime_all(:,kct)
          do i=1,nnode
              kode(i)=kode_all(i,kct)
          enddo
          do i=1,nnode
              pmsic(i)=pmsic_all(i,kct) ! Initial and boundary conditions
          enddo
          if(kprob==3 .or. kprob==4) then
          do i=1,nnode
              kodec(i)=kodec_all(i,kct)
          enddo
          do i=1,nnode
              cmsic(i)=cmsic_all(i,kct) ! Initial and boundary conditions
          enddo
          endif
              
          ! Update time info
          call UpdateTimeDat(kct,nctimes,kprob,Mxprnt,
     & DT,DTMAX,DTMUL,TMAX,maxred,TIMKOD,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & Outtim,Simtim,tomoOuttim,tomoSimtim,
     & numtim,tomonumtim)
          
      ! Parameters for solving adjoint.
      if(ModDims23==2) mlump=1 !Indicates which scheme is used for storage terms
          !2  for Diagonal lumping, as in Finite Diff.
          !1  for Lumped Scheme
          !0  for Consistent Scheme
      mtas=1 ! Iterate scheme.
             ! 1 for Picard iteration scheme; 2 for Newton-Raphson iteration scheme
             ! Since K is independent with adjoint state variable, using Picard is enough.
      mvar=0 ! Indicates the variation of conductivity and moisture capacity within an element for the 
             ! integration of element matrices. 
             ! 0: for constant (equal to average of nodes. 1: for linear variation.
      ! This is for 3-D. Not sure which scheme is used.
      if(ModDims23==3) mlump=2 !Indicates which scheme is used for storage terms

      !call cpu_time(time_start)
      call Find_adjoint_data(hdata_sub,porw_sub,timehdata_sub,ndb,
     & nhwdata,maxnhwdata_sub,kprob,nobwell,noloc,notime,nob,notype,
     & maxnhwdaet)
      
	call adjoint_f(A,B,Decomp,Pvec,
     * Qvec,Rvec,Svec,Xvec,
     * Cang,Sang,
     * Kode,Locate,Nconct,Ndiag,
     * nodmat,Ntotal,p,
     * p1,Q,
     * Te,Tn,x,y,
     * EPSF,IDS,KPROB,mlump,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,
     * hdata_sub,iout,
     * porw_sub,linearpert,lhdata,
     * maxnhwdata_sub,ndb,tmax,
     * sflag,fflag,
     * timeHdata_sub,Kfltyp,DT,mtas,mvar,
     * fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh,Jsh,
     & NNodeMat,NodMatMat,MatGridNum,
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     * bchflag,Joh_node,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,
     & epsv,Angnrm,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nObvWellAdj_sub,ObvWellAdj_sub,ObvWellAdjTime_sub,
     & ObvWellAdjTimeAll_sub,
     & adj_f_AllObvwell,la_AllObvwell,inversetime_AllObvwell,nts_inv,
     & Q1ms,Q2ms,Q3ms,ObvWellAdjporw_sub,tnms,maxnhwdaet,Outtim,
     & SatAdjDoneFlag,nprocs,myrank,niter,unconfined,ModDims23,
     & cc,z,
     & Covoption,nkl,Hfh,gf,lamdaf,
     & Hsh,gs,lamdas,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,PULSE,nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          enddo  ! End of do kct=1,nctimes
          
          if(ERTflag==1) then
              ! Update hdata_sub
              hdata_sub(:,1)=dipole(:,2)
              
      ! Now is parallel at nhwdata in single stress.
      do kct=1,nctimes
          ! Parallel forward
          ! ndb/nde: start/end column of Jfh, Rfh, Rhh, hdatait of each stress.
          ndb=1
          nhwdata=nhwdaet_sub(1)
          nde=nhwdaet_sub(1)
	    do i=2,kct
		  ndb=ndb+nhwdaet_sub(i-1)
		  nhwdata=nhwdaet_sub(i)
		  nde=nde+nhwdaet_sub(i)
          enddo
          nfor=nfor_all(kct)
          !if(rp==1) then
          do j=1,nfor
            do i=1,nnode
              pms(i,j)=pms_all(i,j,kct)
            enddo
          enddo
          !endif
          fortime(:)=fortime_all(:,kct)
          do i=1,nnode
              kode(i)=kode_all(i,kct)
          enddo
          do i=1,nnode
              pmsic(i)=pmsic_all(i,kct) ! Initial and boundary conditions
          enddo
              
          ! Update time info
          call UpdateTimeDat(kct,nctimes,kprob,Mxprnt,
     & DT,DTMAX,DTMUL,TMAX,maxred,TIMKOD,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & Outtim,Simtim,tomoOuttim,tomoSimtim,
     & numtim,tomonumtim)
          
      ! Parameters for solving adjoint.
      if(ModDims23==2) mlump=1 !Indicates which scheme is used for storage terms
          !2  for Diagonal lumping, as in Finite Diff.
          !1  for Lumped Scheme
          !0  for Consistent Scheme
      mtas=1 ! Iterate scheme.
             ! 1 for Picard iteration scheme; 2 for Newton-Raphson iteration scheme
             ! Since K is independent with adjoint state variable, using Picard is enough.
      mvar=0 ! Indicates the variation of conductivity and moisture capacity within an element for the 
             ! integration of element matrices. 
             ! 0: for constant (equal to average of nodes. 1: for linear variation.
      ! This is for 3-D. Not sure which scheme is used.
      if(ModDims23==3) mlump=2 !Indicates which scheme is used for storage terms

      !call cpu_time(time_start)
      call Find_adjoint_data(hdata_sub,porw_sub,timehdata_sub,ndb,
     & nhwdata,maxnhwdata_sub,kprob,nobwell,noloc,notime,nob,notype,
     & maxnhwdaet)
      
	call adjoint_f(A,B,Decomp,Pvec,
     * Qvec,Rvec,Svec,Xvec,
     * Cang,Sang,
     * Kode,Locate,Nconct,Ndiag,
     * nodmat,Ntotal,p,
     * p1,Q,
     * Te,Tn,x,y,
     * EPSF,IDS,KPROB,mlump,MBAND,MXPRNT,
     * NELEM,NNODE,
     * pms,timkod,nts,nhwdata,pmsic,
     * hdata_sub,iout,
     * porw_sub,linearpert,lhdata,
     * maxnhwdata_sub,ndb,tmax,
     * sflag,fflag,
     * timeHdata_sub,Kfltyp,DT,mtas,mvar,
     * fortime,inversetime,DTMUL, dTMAX,nfor,
     & nobwell, noloc,notime,nob,notype,printmessage,
     & nmat,Jfh2,Jsh2,
     & NNodeMat,NodMatMat,MatGridNum,
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,kct,
     * bchflag,Joh_node,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH,
     & epsv,Angnrm,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     & nObvWellAdj_sub,ObvWellAdj_sub,ObvWellAdjTime_sub,
     & ObvWellAdjTimeAll_sub,
     & adj_f_AllObvwell,la_AllObvwell,inversetime_AllObvwell,nts_inv,
     & Q1ms,Q2ms,Q3ms,ObvWellAdjporw_sub,tnms,maxnhwdaet,Outtim,
     & SatAdjDoneFlag,nprocs,myrank,niter,unconfined,ModDims23,
     & cc,z,
     & Covoption,nkl,Hfh2,gf,lamdaf,
     & Hsh2,gs,lamdas,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,PULSE,nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          enddo  ! End of do kct=1,nctimes
          
          ! Sensi difference
          if(fflag==1) Hfh(:,:)=Hfh(:,:)-Hfh2(:,:)
          if(fflag==1) Jfh(:,:)=Jfh(:,:)-Jfh2(:,:)
          if(sflag==1) Hsh(:,:)=Hsh(:,:)-Hsh2(:,:)
          if(sflag==1) Jsh(:,:)=Jsh(:,:)-Jsh2(:,:)
          
          endif
      
      !!! Error !!!
      ! Why 3-D adjoint yields different values with sensi? ! yuli 2019.03.01
      ! Why when nelem>1200, 2-D adjoint yields different values with sensi? ! yuli 2019.11.26
      ! Adjoint has bug. Sensi is identical with forward pert.
      !!! Error !!!
      
      ! Calculate H
    !  CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  if(fflag==1) call JtoH(nkl,maxnhwdata,nmat,
    ! & Hfh,Jfh,gf,lamdaf,nprocs,myrank)
    !  if(sflag==1) call JtoH(nkl,maxnhwdata,nmat,
    ! & Hsh,Jsh,gs,lamdas,nprocs,myrank)
    !  CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
676   continue
      
      if(myrank== 0) then
          call printmessage('SensiH done')
          call printmessage_5('SensiH done')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
    !  if(myrank== 0) then
    !  open(777,file='Jfh.dat')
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
    !  stop
    !  open(777,file='Hfh.dat')
    !  do i=1,maxnhwdata
    !      read(777,'(<nkl>(2XF25.15))') 
    ! & (Hfh(i,k),k=1,nkl)
    !  enddo
    !  close(777)
      
!---------------------------------------------------------------------------
999    continue
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
	! Update Rhf, Rhh, and Rhs by first order approximation.
      ! Rfh = Rff*Jfh
      ! Rhh = Jfh'*Rfh
      
      if(Covoption==1) then
      if(myrank==0) then
          call printmessage("Construct HH'")
          call printmessage_5("Construct HH'")
          call cpu_time(time_start)
      endif
      call calculate_HH(Rhh,maxnhwdata_sub,nkl,
     & fflag,sflag,aflag,nflag,pflag,tsflag,trflag,
     & Hfh,Hsh,Hah,Hnh,Hph,Htsh,Htrh,
     & nprocs,myrank)
      if(myrank== 0) then
          call printmessage("HH' done")
          call printmessage_5("HH' done")
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
    !  if(myrank== 0) then
    !  open(777,file='HH.dat')
    !  do i=1,maxnhwdata
    !      write(777,'(<maxnhwdata>(2XF18.9))') 
    ! & (Rhh(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
    !  endif
    !  CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !  stop
      elseif(Covoption==2) then
      if(myrank==0) then
        call cpu_time(time_start)
        call PrintMessage('')
        call PrintMessage_5('')
        call printmessage('cross-covariance Rfh matrix multiplication')
        CALL PRINTMESSAGE_5(
     & 'cross-covariance Rfh matrix multiplication')
      endif
      call CovMatrix(maxnhwdata,nmat,Rhh,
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
      if(myrank==0) then
          call printmessage('done with matrix multiplication')
          CALL PRINTMESSAGE_5('done with matrix multiplication')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      elseif(Covoption==3) then
      if(myrank==0) then
        call cpu_time(time_start)
        call PrintMessage('')
        call PrintMessage_5('')
        call printmessage('cross-covariance Rfh matrix multiplication')
        CALL PRINTMESSAGE_5(
     & 'cross-covariance Rfh matrix multiplication')
      endif
      call CovMatrix2(maxnhwdata,nmat,Rhh,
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
      if(myrank==0) then
          call printmessage('done with matrix multiplication')
          CALL PRINTMESSAGE_5('done with matrix multiplication')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      endif
      
      ! Printout Rfh
    !  kct=1
    !  if(ModDims23==2) 
    ! &    call PrintoutCov3(nodmat,x,y,
    ! * IDS,MXPRNT,NELEM,NNODE,nts,hdata,iout,
    ! * lhdata,tmax,maxnhwdata,timeHdata,  !moment variables
    ! * fortime,nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
    ! & Nsourc,TomoNcelsrc,max_nsourc,max_nhead,nctimes,
    ! & nmat,   !arguments related to zone are added by Rubin 
    ! & NNodeMat,NodMatMat,MatCenter,Rhh, !20151113
    ! & pflag,Rph_node,ntpump,pumpt,ctp,
    ! & pumptCenter,nnode_pump,node_to_be_est_pump,
    ! & Rppr_node,Rppr_size,
    ! & bchflag,Roh_node,ntBCH,BCHt,ctBCH,
    ! & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
    ! & Roor_node,Roor_size,
    ! & kct,ndb,Kode,
    !& nkl,Covoption,niter,
    ! & fflag,Hfh,gf,lamdaf,Rffr_dia,Jfh,Rfh,
    ! & sflag,Hsh,gs,lamdas,Rssr_dia,Jsh,Rsh,
    ! & aflag,Hah,ga,lamdaa,Raar_dia,Jah,Rah,
    ! & nflag,Hnh,gn,lamdan,Rnnr_dia,Jnh,Rnh,
    ! & tsflag,Htsh,gts,lamdats,Rtstsr_dia,Jtsh,Rtsh,
    ! & trflag,Htrh,gtr,lamdatr,Rtrtrr_dia,Jtrh,Rtrh,
    ! & Hph,gp,lamdap,Rppr_dia,
    ! & nprocs,myrank)
      
      ! Printout Rhh
      !call printRhh(niter,Rhh,maxnhwdata,9472)
!--------------------------------------------------------------------------- 
      !if(myrank==0) then
          if(iout.ge.1 .and. niter==2) then
          ! Print out which pumping test?
          kct=1
          
      call Find_adjoint_data(hdata_sub,porw_sub,timehdata_sub,ndb,
     & nhwdata,maxnhwdata_sub,kprob,nobwell,noloc,notime,nob,notype,
     & maxnhwdaet)
          if(ModDims23==2) 
     &    call PrintoutCov2(nodmat,x,y,
     * IDS,MXPRNT,NELEM,NNODE,nts,hdata,iout,
     * lhdata,tmax,maxnhwdata,timeHdata,  !moment variables
     * fortime,nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
     & Nsourc,TomoNcelsrc,max_nsourc,max_nhead,nctimes,
     & nmat,   !arguments related to zone are added by Rubin 
     & NNodeMat,NodMatMat,MatCenter,Rhh, !20151113
     & pflag,Rph_node,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,
     & bchflag,Roh_node,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,
     & kct,ndb,Kode,
     & nkl,Covoption,
     & fflag,Hfh,gf,lamdaf,Rffr_dia,Jfh,Rfh,
     & sflag,Hsh,gs,lamdas,Rssr_dia,Jsh,Rsh,
     & aflag,Hah,ga,lamdaa,Raar_dia,Jah,Rah,
     & nflag,Hnh,gn,lamdan,Rnnr_dia,Jnh,Rnh,
     & tsflag,Htsh,gts,lamdats,Rtstsr_dia,Jtsh,Rtsh,
     & trflag,Htrh,gtr,lamdatr,Rtrtrr_dia,Jtrh,Rtrh,
     & Hph,gp,lamdap,Rppr_dia,
     & nprocs,myrank)
          if(ModDims23==3) 
     &    call PrintoutCov_3D(nodmat,x,y,z,
     * IDS,MXPRNT,NELEM,NNODE,nts,hdata,iout,
     * lhdata,tmax,maxnhwdata,timeHdata,  !moment variables
     * fortime,nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
     & Nsourc,TomoNcelsrc,max_nsourc,max_nhead,nctimes,
     & nmat,   !arguments related to zone are added by Rubin 
     & NNodeMat,NodMatMat,MatCenter,Rhh, !20151113
     & pflag,Rph_node,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,
     & bchflag,Roh_node,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,
     & kct,ndb,Kode,
     & nkl,Covoption,
     & fflag,Hfh,gf,lamdaf,Rffr_dia,Jfh,Rfh,
     & sflag,Hsh,gs,lamdas,Rssr_dia,Jsh,Rsh,
     & aflag,Hah,ga,lamdaa,Raar_dia,Jah,Rah,
     & nflag,Hnh,gn,lamdan,Rnnr_dia,Jnh,Rnh,
     & tsflag,Htsh,gts,lamdats,Rtstsr_dia,Jtsh,Rtsh,
     & trflag,Htrh,gtr,lamdatr,Rtrtrr_dia,Jtrh,Rtrh,
     & Hph,gp,lamdap,Rppr_dia,
     & nprocs,myrank)
          endif
      !endif
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(mconly.eq.1) return ! mconly: 1=stop after covariance calculation.
!---------------------------------------------------------------------------      
302   continue
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Update h ! yu-li 2018.12.01
      if(myrank==0) then
          call printmessage('Update h')
          call printmessage_5('Update h')
          call cpu_time(time_start)
      endif
      if(hflag==1) 
     & call fourDVar3(Rhh,hdata_sub,hdatait_sub,maxnhwdata_sub,
     & Rhhr,werr_sub,Rhhr_dia,esth,
     & nprocs,myrank)
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank== 0) then
          call printmessage('Update h done.')
          call printmessage_5('Update h done.')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      !if(hflag==1) then
      !    do n=1,maxnhwdata
      !      hdata(n,2) = inith(n) + esth(n)
      !    enddo
      !endif
      
      ! Decompose Rhh
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Decompose Rhh')
          call printmessage_5('Decompose Rhh')
          call cpu_time(time_start)
      endif
      Rhh_backup(:,:)=Rhh(:,:) ! Backup Rhh for the different stablizer
      call invRhh(Rhh,maxnhwdata_sub,werr_sub,porw_sub,
     & hflag,Rhhr,
     & MethodFlag,L,aQR,cQR,
     * nprocs,myrank)
      Rhh(:,:)=Rhh_backup(:,:) ! Backup Rhh for the different stablizer.
                               ! Can turn it off and test whether the solution can jump out to another better minima.
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Decompose Rhh done.')
          call printmessage_5('Decompose Rhh done.')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
      
      ! Cokrig like update
      ! Rhh*X = Rfh
      ! f = f + X*(h-h)
      ! Rff = Rff - X*Rfh
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) then
          call printmessage('Update parameter')
          call printmessage_5('Update parameter')
          call cpu_time(time_start)
      endif
      
      if(Covoption==1) then
		call cokrig2_ROSLE(x,y,nodmat,nelem,nnode,
     c nsolver,hdata_sub,hdatait_sub,iout,porw_sub,werr_sub,
     c maxnhwdata_sub,printmessage,nmat,
     & MethodFlag,L,aQR,cQR,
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
          
      elseif(Covoption==2 .or. Covoption==3) then
          
		call cokrig2(x,y,nodmat,nelem,nnode,
     c nsolver,hdata_sub,hdatait_sub,iout,porw_sub,werr_sub,
     c maxnhwdata_sub,printmessage,nmat,
     & MethodFlag,L,aQR,cQR,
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
          
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank== 0) then
          call printmessage('Update parameter done.')
          call printmessage_5('Update parameter done.')
          call cpu_time(time_end)
          write(string,*) (time_end-time_start)/60,'min'
          call printmessage(string)
          call printmessage_5(trim(adjustl(string)))
      endif
568   continue
      
      enddo  ! End of do while(niter<=lastiter)
!---------------------------------------------------------------------------     
303   continue
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      if(niter>lastiter) niter=niter-1
!---------------------------------------------------------------------------       
304   continue
      
      ! Plot well location in tecplot geometry form.
      if(myrank==0) then
      if(fflag==1) then
        open(unit=61,file='O-kestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        if(ModDims23==3) 
     &  call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(sflag==1) then
        open(unit=61,file='O-sestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        if(ModDims23==3) 
     &  call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(aflag==1) then
        open(unit=61,file='O-aestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(nflag==1) then
        open(unit=61,file='O-nestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        if(ModDims23==3) 
     &  call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(tsflag==1) then
        open(unit=61,file='O-tsestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        if(ModDims23==3) 
     &  call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(trflag==1) then
        open(unit=61,file='O-trestimate.dat',ACCESS='APPEND')
        if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        if(ModDims23==3) 
     &  call well_tecplot_geometry_3d2(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,z,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        close(61)
      endif
      if(pflag==1) then
        open(unit=61,file='O-pestimate.dat',ACCESS='APPEND')
        if(ntpump==1) then
          if(ModDims23==2) 
     &  call well_tecplot_geometry(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,ids,61)
        else
          if(ModDims23==2) 
     &  call well_tecplot_geometry_3d(Nsourc,ObvWellTecplot,
     &      nObvWellTecplot,max_nsourc,
     &      x,y,nnode,max_nhead,
     &      TomoNcelsrc,nctimes,tmax,ids,61)
        endif
        close(61)
      endif
      endif ! End of if(myrank==0) then
      
      ! Restart
      if(myrank==0) then
      write(nstr,*) niter+restart_niter
      OPEN(21,FILE='Restart'//trim(adjustl(nstr))//'.dat',
     &         form='binary')
        if(fflag==1) call WriteRestart_zone(Rffr,isize,Estf,nmat,21)
        if(sflag==1) call WriteRestart_zone(Rssr,isize,ests,nmat,21)
        if(aflag==1) call WriteRestart_zone(Raar,isize,Esta,nmat,21)
        if(nflag==1) call WriteRestart_zone(Rnnr,isize,estn,nmat,21)
        if(tsflag==1) call WriteRestart_zone(Rtstsr,isize,Estts,nmat,21)
        if(trflag==1) call WriteRestart_zone(Rtrtrr,isize,esttr,nmat,21)
      if(pflag==1) call WriteRestart_zone(Rppr_node,Rppr_size,estp,
     &                                     nnode_pump*ntpump,21)
      close(21)
      if(Restart_Flag>=2) then
        tmp_nstr='copy '//'Restart'//trim(adjustl(nstr))//'.dat'//
     &           ' "'//trim(adjustl(path_restart))//'"'
        CALL system(trim(adjustl(tmp_nstr)))
      endif
      endif ! End of if(myrank==0) then
      
	MMOC = 1
      if(myrank==0) then
	call cpu_time(time_end)
      open(unit=98,file='O-criteria.dat',ACCESS='APPEND')
	write(98,*) 
	write(98,*) 'head tol: abs(bigdif - previous bigdif)'
      write(98,*) 'k tol: abs[(var(ln) - previous var(ln))/var(ln)]'
      write(98,*) 's tol: abs[(var(ln) - previous var(ln))/var(ln)]'
      write(98,*) 'L2 norm: MSE, mean(sigma[abs(h - h)^2])'
      write(98,*) 'L2 avg: (avg1-avg2)^2'
      write(98,*) 'L2 std: (std1-std2)^2'
      write(98,*) 'L2 cor: 2*std1*std2*(1-cor)'
      write(98,*) 'stabilizer: dynamic stabilizer'
      write(98,*) 'L1 norm: MAE, mean(sigma[abs(h - h)])'
      write(98,*) 'Loo: L infinite norm, bigdif, max[abs(h - h)]'
      write(98,*) 'Var ln(K): mean[(f - mean[f])^2], 
     &f=ln(K)-mean[ln(K)]'
      write(98,*) 'Var ln(Ss): mean[(s - mean[s])^2], 
     &s=ln(Ss)-mean[ln(Ss)]'
	time_all=(time_end-time_begin)/60/60
	write(string,'("Total elapsed time is: ",
     *f10.3," hr")') time_all
	CALL PRINTMESSAGE(string)
      CALL PRINTMESSAGE_5(trim(adjustl(string)))
	write(98,*) string
	close(98) ! criteria.dat
      !close(1) ! rstart.dat
      close(91) ! scatterplot_head.dat
      endif ! End of if(myrank==0) then
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Printout head field at the last iteration.
      !mponly=1
      !timkod=0
      !if(myrank==0) then
      !    IF ( nout==1 ) OPEN (11,FILE = filout,STATUS = 'UNKNOWN')
      !    if (max_nhead > 0) open(54,file='O-FwdObs.dat')
      !endif ! End of if(myrank==0) then
      !goto 101
!---------------------------------------------------------------------------       
	return
      
c     GO TO 1   !go to 1 to ensure the end or restart
 
 1101 FORMAT (' STORAGE CHECK',//,
     &        '  THE DIMENSION OF  DBL SHOULD BE GREATER THAN ',I15,/,
     &        '  THE DIMENSION OF sng SHOULD BE GREATER THAN ',I15,/,
     &        '  THE DIMENSION OF INTG SHOULD BE GREATER THAN ',I15,//)
 1201 FORMAT (20A)
      ENDfunction MMOC
!*==concnt.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- this is the main subroutine for the finite element computations.
C***********************************************************************
C Modified by Jianwei Xiang for concentration source
      SUBROUTINE MAINSB(A,B,Bq,Decomp,Pvec,Qvec,Rvec,Svec,Xvec,Angnrm,
     &                  Cang,Conc,Concp,Concpn,Cs,Outtim,P,Ppp,P1,Q,
     &            Qsourc,Csourc,Q1,Q2,Sang,Solflx,Te,Tn,X,Y,Kode,Kodec,
     &                  Locate,Nconct,Ndiag,Nelsrc,Nodb,Nodbtc,Nodhead,
     &                  Nodel,Nodmat,Ntotal,Epsc,Epsf,Epsv,Idbtc,Idhead,
     &                  Ids,Ihead,Itermx,Itschm,Kfltyp,Kprob,Lump,Mband,
     &                  Mxprnt,Nbndry,Nbtc,Nhead,Nconc,Nelem,Nmat,Nnode,
     &              Nout,Nsourc,Nvar,Title,Tol,Xic,Xif,Iflag,Pulse,
     * pms,timkod,nts,nts_inv,pmsic,nhwdata,lhdata,hdata,nosample,
     * porw,mreadh,DT,DTMAX,DTMUL,TMAX,MAXRED,
     *hdatait,ndb,
     *Impulse,
     * maxnhwdata,timeHdata,samplefile,starttime,etime,
     *fortime,numtim,nfor,printmessage,
     *mponly,validationFlag,    ! Validation flag           !!!yu-li 2015.08.13
     *recovertime,tracstarttime,tracetime,
     *q_seepage_bc,kct,Simtim,
     &	! Seepage face bc 2015.10.09, zonational method add by Rubin
     *pflag,NodMatMat,p_node,ntpump,pumpt,
     *bchflag,BCH_node,ntBCH,BCHt,
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,cms,cmsic,myrank,nprocs,
     & unconfined,ForParaFlag,ModDims23,PertAdj,
     & cc,z,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      use sle_dims
     
     
      use material
      IMPLICIT NONE
	include "mpif.h"
      EXTERNAL :: printmessage
!*--********************************************************************
!A PASSED - A
!A OUTPUT - B
!A PASSED - BQ
!A PASSED - DECOMP
!A PASSED - PVEC
!A PASSED - QVEC
!A PASSED - RVEC
!A PASSED - SVEC
!A PASSED - XVEC
!A PASSED - ANGNRM
!A PASSED - CANG
!A OUTPUT - CONC
!A OUTPUT - CONCP
!A INPUT  - CONCPN
!A OUTPUT - CS
!A OUTPUT - OUTTIM
!A OUTPUT - P
!A OUTPUT - PPP
!A OUTPUT - P1
!A INPUT  - Q
!A OUTPUT - QSOURC
!A PASSED - Q1
!A PASSED - Q2
!A PASSED - SANGti
!A PASSED - SOLFLX
!A PASSED - TE
!A PASSED - TN
!A PASSED - X
!A PASSED - Y
!A INPUT  - KODE
!A PASSED - KODEC
!A PASSED - LOCATE
!A PASSED - NCONCT
!A PASSED - NDIAG
!A OUTPUT - NELSRC
!A INPUT  - NODB
!A OUTPUT - NODBTC
!A OUTPUT - NODHEAD
!A PASSED - NODEL
!A INPUT  - NODMAT
!A PASSED - NTOTAL
!A PASSED - EPSC
!A PASSED - EPSF
!A PASSED - EPSV
!A INPUT  - IDBTC
!A INPUT  - IDHEAD
!A INPUT  - IDS
!A PASSED - IHEAD
!A INPUT  - ITERMX
!A INPUT  - ITSCHM
!A INPUT  - KFLTYP
!A INPUT  - KPROB
!A INPUT  - LUMP
!A INPUT  - MBAND
!A INPUT  - MXPRNT
!A INPUT  - NBNDRY
!A INPUT  - NBTC
!A INPUT  - NHEAD
!A INPUT  - NCONC
!A INPUT  - NELEM
!A INPUT  - NMAT
!A INPUT  - NNODE
!A INPUT  - NOUT
!A INPUT  - NSOURC
!A INPUT  - NVAR
!A OUTPUT - TITLE
!A INPUT  - TOL
!A INPUT  - XIC
!A OUTPUT - XIF
!A INPUT  - IFLAG
!A UNUSED - PULSE
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       CONCNT   CONECT   ELMDAT   ILUCG    INFLUX
!             ISCANCELSIGNALLED MATDAT   MATRIX   MOIST    MOVE
!             NODDAT   OUTPUT   PRINTMESSAGE      SPECIFY
! called by   MMOC
! modifies    ** NOTHING **
! passes arg  AK3
! uses value  /MAT/    AK1      AK2      AK3      DLONG    DMOL
!             DTR
! local vars  AA       DT       DTMAX    DTMUL    DTOLD    DTP
!             EPSLN1   EPSLON   ERR      GDLG     I        ICONV
!             IDUM     IN       IPRINT   IT       ITER     K
!             KSTDY    LA       MAXRED   MMOC     N        NMAX
!             NPRINT   NREDUC   NTP      NUMTIM   NX       PMUL
!             QIN      QOUT     QTOT     RETLOG   SCHEME   STORE
!             STRING   SUMD     SUMKD    TIME     TIMEP    TIMKOD
!             TMAX     VOL      VOL0     WEIGHT   XDT      XI1
!             XI2      XK22
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      
      integer ierr,nprocs,myrank
      REAL*8 aa ,  Angnrm , 
     &      Cang , Conc , Concp , Concpn , Cs , 
     & dtmul,dtold,dtp,time,timep,tmax,dt,dtmax,recovertime                !JSC, add recovertime
      REAL*8 Epsc , Epsf , epsln1 , epslon ,
     &     Epsv , err ,  Outtim , P , P1 , pmul ,  Ppp ,
     &     Pulse ,Q,Q1,Q2 
      REAL*8 qin , qout , Qsourc , Csourc , Sang ,  Solflx ,
     &     sumd , sumkd , Te , Tn , Tol ,
     &      vol,vol0,qtot 
      REAL*8 X , xdt , xi1 , xi2 , Xic , Xif , xk22 , Y 
      INTEGER iconv , Idbtc , Idhead , Ids , idum , Iflag ,
     &        Ihead , iprint , it , iter ,
     &        Itermx , Itschm , Kfltyp , Kode , Kodec, nbcn
      INTEGER Kprob , kstdy , la , Locate , Lump , maxred , Mband ,
     &    mmoc ,  Mxprnt ,  Nbtc ,Nbndry,
     &        Nconc , Nconct , Ndiag , Nelem , Nelsrc , Nhead , Nmat
      INTEGER nmax , Nnode , Nodb , Nodbtc , Nodel , Nodhead , Nodmat ,
     &        Nout , nprint , nreduc ,  Nsourc , Ntotal , ntp ,
     &        numtim , Nvar  , Nelm, nus, node,maxnhwdata
C*** End of declarations inserted by SPAG
	real*8 hdata,hdatait,bq,dum,timkod
	integer nhwdata,lhdata,nosample,ndb,nsrc
      character*64 boundin
      character*2 porw(maxnhwdata)
	CHARACTER*64 samplefile
	integer Impulse
	integer MomFlag,mreadh
	integer nts,nts_inv,nfor
	real*8 timeHdata(maxnhwdata)
	real*8 Moment0(nnode)
      DIMENSION IDUM(6),DUM(6)
	integer mponly 
	integer validationFlag   ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
      
      integer i,j,k,n,in
      
      REAL*8 A , B ,  Decomp , Pvec , Qvec ,Rvec,Svec, Xvec,solution
      REAL*8 pmsic,xtrash,ytrash,pms,stime
      real*8 csrc,flux,qsrc,fortime(nts)

      CHARACTER*128 string,string2,string3
 
      DIMENSION A(Nnode,Mband) , Angnrm(Nnode) , B(Nnode) , Bq(Nnode) ,
     &          Cang(Nelem) , Conc(Nconc) , Cs(Nconc) , Concp(Nconc) ,
     &          Concpn(Nconc) , Decomp(Nnode,Mband) , Kode(Nnode) ,
     &          Kodec(Nconc) , Locate(Nnode) , Nconct(Nnode,Mband) ,
     &          Ndiag(Nnode) , Nelsrc(Nsourc) , Nodb(Nbndry) ,
     &          Nodbtc(Nbtc) , Nodhead(Nhead) , Nodel(Nnode,64) ,
     &          Nodmat(Nelem,9) , Ntotal(Nnode) , Outtim(Mxprnt) ,
     &          P(Nnode) , Ppp(Nnode) , Pvec(Nnode) , P1(Nnode) ,
     &          Q(Nnode) , Qsourc(Nsourc) ,Csourc(Nsourc), Qvec(Nnode) , 
     &		  Q1(Nnode) ,solution(nnode),
     &          Q2(Nnode) , Rvec(Nnode) , Sang(Nelem) , Solflx(Nconc) ,
     &          Svec(Nnode) , Te(Nelem) , Tn(Nnode) , X(Nnode) ,
     &       Xvec(Nnode) , Y(Nnode),
     * pms(nnode,nts_inv),pmsic(nnode),lhdata(maxnhwdata),
     * hdata(maxnhwdata,2),hdatait(maxnhwdata)
      real*8 starttime(nsourc),etime(nsourc)
      real*8 tracstarttime(nsourc),tracetime(nsourc)
      real*8 qnsour(nsourc),cnsour(nsourc) !!add by JX 2014, source term
      DIMENSION xk22(4)
      CHARACTER*6 scheme(2)
      CHARACTER*7 weight(2)
      CHARACTER*10 store(3)
      CHARACTER*20 Title(20)
	   
	REAL(8), PARAMETER :: dalta = 1.d-10

      DATA scheme/'PICARD' , 'NEWTON'/ , store/'CONSISTENT' ,
     &     '    LUMPED' , '  DIAGONAL'/ , weight/'AVERAGE' , ' LINEAR'/
      
      ! Time varying prescribed head boundary condition. Added by Yu-Li Wang 2015.06.
      Integer col_tvhbc, total_time_tvhbc, total_node_tvhbc
	Integer, allocatable :: node_number_tvhbc(:,:)
	real*8, allocatable :: time_tvhbc(:,:), bc_tvhbc(:,:)
	
      ! Time varying prescribed flux boundary condition. Added by Yu-Li Wang 2015.06.
	Integer col_tvfbc, total_time_tvfbc, total_node_tvfbc
	Integer, allocatable :: node_number_tvfbc(:,:)
	real*8, allocatable :: time_tvfbc(:,:), bc_tvfbc(:,:)
      
      ! Time varying seepage flux boundary condition. Added by Yu-Li Wang 2015.06.
      Integer col_tvsfbc, total_time_tvsfbc, total_node_tvsfbc
	Integer, allocatable :: node_number_tvsfbc(:,:)
	real*8, allocatable :: time_tvsfbc(:,:), bc_tvsfbc(:,:)
      
      Integer nforback
      
      ! Seepage face bc 2015.10.09
      integer ichecknow_seepage,ichecknow_num
      real*8 q_seepage_bc(nnode)	 
      real*8 p_seepage_previous(nnode),q_seepage_previous(nnode)
      real*8 p_seepage_criteria,q_seepage_criteria
      
      integer kct    ! Currently, is at kct stress.
      CHARACTER*64 nstr
      
      real*8 Simtim(Mxprnt)
      integer simprint,dtoldFlag
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag,NodMatMat(nmat,9)
      real*8 p_node(nnode*ntpump)
      integer ntpump
      real*8 tmp_p_node(nnode),pumpt(maxnd)
      
      integer maxnhwdaet
      real*8 Q1ms(nnode,maxnhwdaet),Q2ms(nnode,maxnhwdaet),
     & Q3ms(nnode,maxnhwdaet)
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 cms(nnode,nts_inv),cmsic(nconc)
      
      logical unsat
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,ntBCH
      real*8 BCH_node(nnode*ntpump),BCHt(maxnd)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 time_start,time_end
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3),Q3(nnode)
      
      ! Solute Balance
      real*8 BLC
      
      ! DNAPL
      real*8 KN
      
      ! Solute Adjoint
      integer AdjFlag,lochdata,samptime,LocType
      
      ! Forward solver parallel
      integer ForParaFlag
      
      ! Time varying prescribed conc. boundary condition.
      Integer col_tvcbc,total_time_tvcbc,total_node_tvcbc
	integer,allocatable :: node_number_tvcbc(:,:)
	real*8,allocatable:: time_tvcbc(:,:),bc_tvcbc(:,:)
      
      ! River
      integer, allocatable :: river(:,:),nriver(:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nnriver,max_nriver
      real*8 x1,x2,y1,y2,dist,dist2,dist3,tmp
      integer m,mm
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! KLE Perturbation or Adjoint
      integer PertAdj
      
      real*8 tmp1,tmp2
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      
	!NUS=4    !JSC,  ! Determine if this is a triangular(NUS=3) or rectangular element(NUS=4)
	!IF(NODMAT(1,3)==NODMAT(1,4) .or. NODMAT(1,4).EQ.0) NUS=3   !JSC,
      IF ( Itschm==2 ) Xif = 1.0  ! Xif: Time weighting factor for the flow equation. Itschm: 2=Newton-Raphson, 1=Picard.
                               !fully implicit
      xi1 = Xif
      xi2 = Xif - 1.0
C
C--   if transient flow and transport is involved, read simulation
C     time parameters.
      kstdy = 1	! kstdy: 1=steady state, 0=transient state.
      IF ( Kprob/=1 ) THEN         !If other than steady flow simulation,
        IF ( Kprob/=3 ) kstdy = 0    !transient flow is involved.
      else
        if(mponly .ne. 1) fortime(1)=1.
      ENDIF
	
      if(mponly==1 .and. myrank==0) then
        IF ( Kprob==1 ) CALL PRINTMESSAGE("STEADY-STATE FLOW")
        IF ( Kprob==1 ) CALL PRINTMESSAGE_5("STEADY-STATE FLOW")
        IF ( Kprob==2 ) CALL PRINTMESSAGE('TRANSIENT-STATE FLOW')
        IF ( Kprob==2 ) CALL PRINTMESSAGE_5('TRANSIENT-STATE FLOW')
        IF ( Kprob==3 ) CALL PRINTMESSAGE(
     &'STEADY FLOW AND TRANSIENT        SOLUTE TRANSPORT')
        IF ( Kprob==3 ) CALL PRINTMESSAGE_5(
     &'STEADY FLOW AND TRANSIENT        SOLUTE TRANSPORT')
        IF ( Kprob==4 ) CALL PRINTMESSAGE(
     &'TRANSIENT FLOW AND TRANSIENT     SOLUTE TRANSPORT')
        IF ( Kprob==4 ) CALL PRINTMESSAGE_5(
     &'TRANSIENT FLOW AND TRANSIENT     SOLUTE TRANSPORT')
          
        IF ( Nout==1 ) THEN          !Write to output.dat
            IF ( Kfltyp==0 ) WRITE (11,1101) !horizontal plane flow
            IF ( Kfltyp==1 ) WRITE (11,1102) !vertical axiymmetic flow
            IF ( Kfltyp==2 ) WRITE (11,1103) !vertical plane flow
            IF ( Kprob==1 ) WRITE (11,2001)  !steady flow
            IF ( Kprob==2 ) WRITE (11,2002)  !transient flow
            IF ( Kprob==3 ) WRITE (11,2003)  !steady flow with transient transport
            IF ( Kprob==4 ) WRITE (11,2004)  !transient flow and transport
 
            WRITE (11,1106) Title , Nnode , Mband , Nelem , Nmat ,
     &                  scheme(Itschm) , Itermx , Tol , store(Lump + 1)
     &                  , weight(Nvar + 1) , Xif , Xic
            IF ( kstdy==0 .OR. Kprob==3 ) WRITE (11,1107) dt , dtmax ,
     &          maxred , dtmul , tmax
        ENDIF
      endif ! End of if(mponly==1) then
 
 1101 FORMAT ('1 HORIZONTAL PLANE FLOW',//)
 1102 FORMAT ('1 AXISYMMETRIC FLOW',//)
 1103 FORMAT ('1 VERTICAL PLANE FLOW',//)
 2001 FORMAT (' ',50('*'),//,18X,'STEADY-STATE FLOW',//,' ',50('*'),//)
 2002 FORMAT (' ',50('*'),//,18X,'TRANSIENT-STATE FLOW',//,' ',50('*'),
     &        //)
 2003 FORMAT (' ',50('*'),//,18X,'STEADY FLOW AND TRANSIENT SOLUTE ',
     &        'TRANSPORT',//,' ',50('*'),//)
 2004 FORMAT (' ',50('*'),//,18X,'TRANSIENT FLOW AND TRANSIENT SOLUTE ',
     &        'TRANSPORT',//,' ',50('*'),//)
      

      IF ( Kprob>2 ) THEN
C       if transport is involved, calculate constants
        sumd = 0.
        DO i = 1 , Nmat
          ! Yu-Li 2016.01.11 Separate material and computational grid start
          !sumd = sumd + DLONG(i) + DTR(i) + DMOL(i)
          sumd = sumd + DLONG_MatGrid(i) + DTR_MatGrid(i) 
     &                + DMOL_MatGrid(i)
          ! Yu-Li 2016.01.11 Separate material and computational grid end
        ENDDO
        sumkd = sumd + AK1 + AK2 + AK3
        DO i = 1 , Nnode
          Cs(i) = 0.
        ENDDO
      ENDIF
      
C     If transient flow simulation is involved,
C--   compute the initial moisture stored in the domain
c      IF(KPROB.EQ.2.OR.KPROB.EQ.4) CALL MASS(KFLTYP,NELEM,NNODE,NODMAT,
c     *                                       P,TN,VOL0,X,Y)
      
C--   setup for IC and BC
      !!! Different IC and BC for different stress
      ! Read IC
      open(13,file='time_vary_h_ic.dat')
      read(13,*) j
      if(j/=0) then
          do j=1,kct-1
              read(13,*)
          enddo
          read(13,*) (p(j),j=1,nnode)
          close(13)
          ! Convert to pressure head
          if(Kfltyp/=0) then
              do j=1,nnode
                  p(j)=p(j)-Ihead*z(j)
              enddo
          endif
          do j=1,nnode
              if(kode(j)<1) pmsic(j)=p(j)
          enddo
      endif
      close(13)
      
      !!!
	  do j=1,nnode
          p1(j)=pmsic(j)
          p(j)=pmsic(j)
          ! pmsic: store initial condition and boundary condition in the form of pressure head. 
	  enddo
        if(kprob>=3 .and. kprob<=4) then
            do j=1,nconc
              Conc(j)=cmsic(j)
              Concp(j)=cmsic(j)
              Concpn(j)=cmsic(j)
            enddo
          ! Conc: solution at t
          ! Concp: solution at t-1
          ! Concpn: ???
        endif
      
C--   setup for time integration
      time=0.       ! Current time step.
      ntp = 0		  ! Number of time step.
      timep = 0     ! Previous simulation time.
      qin = 0.      ! Cumulative inflow.
      qout = 0.     ! Cumulative outflow.
      qtot = 0.     ! Cumulative netflow.
      vol0 = 0.     ! Cumulative change in storage.
 
      epslon = 1.0E+30
      dtp = dt		! Previous dt.
      dtold = dt
      nprint = 1
      simprint = 1
      dtoldFlag = 0
      iprint = 0    ! For tecplot software
      
      if(mponly==1) then
        IF ( trim(adjustl(Title(1)))=='REST' ) THEN          !Check if this is a restart
c	      READ(1,*) TIMEP,DT,QTOT,VOL0
            READ (1,*) timep , xdt , qtot , vol0  ! DT has been change to XDT so that
	       ! new dt will be used instead of the xdt
	       ! which is the last dt when restart file is created.
            DO i = 1 , Nnode
                IF ( Nconc==1 ) READ (1,*) idum , P1(i) , P(i)
           IF ( Nconc==Nnode ) READ (1,*) idum , P1(i) , P(i) , Concp(i)
            ENDDO
        ENDIF
      endif
      
      !! Seepage face bc 2015.10.09 start
      ! Flag for seepage face boundary condition.
      ichecknow_seepage = 0
      
      ichecknow_num = 0 ! Number of seepage face change in single iteration.
      do i=1,nnode
          p_seepage_previous(i) = p(i)
          q_seepage_previous(i) = Q(i)
      enddo
      !! Seepage face bc 2015.10.09 end
      
      DO i = 1 , Nnode
          Ppp(i) = P1(i)	! Right now P1 is Initial Condition and Boundary Condition.
                            ! After here, Ppp will represent head solution at (t-1) 
	                      ! and P1 will represent head solution at t.	
      ENDDO
      
      ! Read time varying prescribed head/flux boundary condition data. Added by Yu-Li Wang 2015.06.
      if ((timep+dt)<=dt) then
	    open(unit=90,file='time_vary_h_bc.dat')
          do i=1,(kct-1)
	      read(90,*) total_node_tvhbc
            if (total_node_tvhbc<=0) then
              continue
            else
              do j=1,total_node_tvhbc+2
                  read(90,*)
              enddo
            endif
          enddo
          read(90,*) total_node_tvhbc
	endif
	if (total_node_tvhbc<=0) then
		close(90)
	else
	    ! Read data
		  read(90,*) total_time_tvhbc
		  if(allocated(node_number_tvhbc)) deallocate (node_number_tvhbc)
		  if(allocated(time_tvhbc)) deallocate (time_tvhbc)
		  if(allocated(bc_tvhbc)) deallocate (bc_tvhbc)
	    allocate(node_number_tvhbc(total_node_tvhbc,1))
	    allocate(time_tvhbc(1,total_time_tvhbc+2))
	    allocate(bc_tvhbc(total_node_tvhbc,total_time_tvhbc+2))
          Call read_time_vary_prescribed_head_bc(pmsic,Kode,             ! Time varying prescribed head boundary condition. Added by Yu-Li Wang 2015.06.
     &      timep,dt,tmax,Nnode,kfltyp,ihead,z,
     &      col_tvhbc,
     &      total_time_tvhbc,total_node_tvhbc,node_number_tvhbc,     
     &      time_tvhbc,bc_tvhbc)
      endif
      
      ! For first order analysis start
      ! River each time step perturbs respectivily.
   !   do i=1,total_node_tvhbc
   !     bc_tvhbc(total_node_tvhbc,kct) = 
   !  &     bc_tvhbc(total_node_tvhbc,kct) + 0.1
   !   enddo
      ! River all time steps perturbe simultaneously.
   !   if(kct==1) then
   !   
   !   elseif(kct==2) then
   !       do i=1,total_node_tvhbc
   !         bc_tvhbc(total_node_tvhbc,:) = 
   !  &      bc_tvhbc(total_node_tvhbc,:) + 0.1
   !       enddo
   !   endif
      ! Pumping well
   !     if(kct==1) then
   !     
   !     else
   !         qsourc(kct-1) = qsourc(kct-1) + 0.1
   !     endif
      ! K
   !   if(kct==1) then
   !     
   !   else
   !     satk(1,kct-1) = satk(1,kct-1) + 0.1
   !     satk(1,kct-1+100) = satk(1,kct-1+100) + 0.1
   !     if(kct>=3) then
   !       satk(1,kct-2) = satk(1,kct-2) - 0.1
   !       satk(1,kct-2+100) = satk(1,kct-2+100) - 0.1
   !     endif
   !   endif
      ! alpha
   !   if(kct==1) then
   !     
   !   else
   !     do i=1,5
   !     alphak(1,(kct-2)*5+i) = alphak(1,(kct-2)*5+i) + 0.05
   !     alphak(2,(kct-2)*5+i) = alphak(2,(kct-2)*5+i) + 0.05
   !     alphat((kct-2)*5+i) = alphat((kct-2)*5+i) + 0.05
   !     enddo
   !     if(kct>=3) then
   !       do i=1,5
   !       alphak(1,(kct-3)*5+i) = alphak(1,(kct-3)*5+i) - 0.05
   !       alphak(2,(kct-3)*5+i) = alphak(2,(kct-3)*5+i) - 0.05
   !       alphat((kct-3)*5+i) = alphat((kct-3)*5+i) - 0.05
   !       enddo
   !     endif
   !   endif
      ! For first order analysis end
      
      if ((timep+dt)<=dt) then
	    open(unit=90,file='time_vary_f_bc.dat')
          do i=1,(kct-1)
	      read(90,*) total_node_tvfbc
            if (total_node_tvfbc<=0) then
              continue
            else
              do j=1,total_node_tvfbc+2
                  read(90,*)
              enddo
            endif
          enddo
	    read(90,*) total_node_tvfbc
	endif
	if (total_node_tvfbc<=0) then
		close(90)
	else
	    ! Read data
		  read(90,*) total_time_tvfbc
		  if(allocated(node_number_tvfbc)) deallocate (node_number_tvfbc)
		  if(allocated(time_tvfbc)) deallocate (time_tvfbc)
		  if(allocated(bc_tvfbc)) deallocate (bc_tvfbc)
	    allocate(node_number_tvfbc(total_node_tvfbc,1))
	    allocate(time_tvfbc(1,total_time_tvfbc+2))
	    allocate(bc_tvfbc(total_node_tvfbc,total_time_tvfbc+2))
          Call read_time_vary_prescribed_flux_bc(Q,timep,dt,tmax,Nnode,       ! Time varying prescribed flux boundary condition. Added by Yu-Li Wang 2015.06.
     &      Kode,col_tvfbc,
     &      total_time_tvfbc,total_node_tvfbc,node_number_tvfbc,     
     &      time_tvfbc,bc_tvfbc)
      endif
      
      if ((timep+dt)<=dt) then
	    open(unit=90,file='time_vary_seepage_f_bc.dat')
          do i=1,(kct-1)
	      read(90,*) total_node_tvsfbc
            if (total_node_tvsfbc<=0) then
              continue
            else
              do j=1,total_node_tvsfbc+2
                  read(90,*)
              enddo
            endif
          enddo
	    read(90,*) total_node_tvsfbc
	endif
	if (total_node_tvsfbc<=0) then
		close(90)
	else
	    ! Read data
		  read(90,*) total_time_tvsfbc
		  if(allocated(node_number_tvsfbc)) deallocate (node_number_tvsfbc)
		  if(allocated(time_tvsfbc)) deallocate (time_tvsfbc)
		  if(allocated(bc_tvsfbc)) deallocate (bc_tvsfbc)
	    allocate(node_number_tvsfbc(total_node_tvsfbc,1))
	    allocate(time_tvsfbc(1,total_time_tvsfbc+2))
	    allocate(bc_tvsfbc(total_node_tvsfbc,total_time_tvsfbc+2))
          Call read_time_vary_seepage_flux_bc(Q,timep,dt,tmax,Nnode,       ! Time varying seepage flux boundary condition. Added by Yu-Li Wang 2015.06.
     &      Kode,col_tvsfbc,
     &      total_time_tvsfbc,total_node_tvsfbc,node_number_tvsfbc,     
     &      time_tvsfbc,bc_tvsfbc)
      endif
      
      if(kprob==3 .or. kprob==4) then
      ! Read time varying prescribed conc boundary condition data. Added by Yu-Li Wang 2015.06.
      open(unit=90,file='time_vary_c_bc.dat')
      do i=1,(kct-1)
          read(90,*) total_node_tvcbc
          if (total_node_tvcbc<=0) then
            continue
          else
            do j=1,total_node_tvcbc+2
                read(90,*)
            enddo
          endif
      enddo
      read(90,*) total_node_tvcbc
	if (total_node_tvcbc<=0) then
		close(90)
	else
	    ! Read data
		  read(90,*) total_time_tvcbc
		  if(allocated(node_number_tvcbc)) deallocate (node_number_tvcbc)
		  if(allocated(time_tvcbc)) deallocate (time_tvcbc)
		  if(allocated(bc_tvcbc)) deallocate (bc_tvcbc)
	    allocate(node_number_tvcbc(total_node_tvcbc,1))
	    allocate(time_tvcbc(1,total_time_tvcbc+2))
	    allocate(bc_tvcbc(total_node_tvcbc,total_time_tvcbc+2))
          Call read_time_vary_prescribed_head_bc(cmsic,Kodec,            ! Time varying prescribed head boundary condition. Added by Yu-Li Wang 2015.06.
     &      timep,dt,tmax,Nnode,1,0,z,
     &      col_tvcbc,
     &      total_time_tvcbc,total_node_tvcbc,node_number_tvcbc,    
     &      time_tvcbc,bc_tvcbc)
      endif
      endif
      ! End of read time varying prescribed head/flux boundary condition data. Added by Yu-Li Wang 2015.06.
      
      ! Insert time varying prescribed head/flux boundary condition time into desired printout time outtim(:).
      if (total_node_tvhbc>0) then
      !do j=1,nctimes
	  do i=1,(total_time_tvhbc+2)
	    if(timkod==0) then
            call sorttime(time_tvhbc(1,i),Outtim,numtim,Mxprnt)
          endif
            call sorttime(time_tvhbc(1,i),Simtim,numtim,Mxprnt)
        enddo
      !enddo
      endif
      if (total_node_tvfbc>0) then
      !do j=1,nctimes
	  do i=1,(total_time_tvfbc+2)
	    if(timkod==0) then
            call sorttime(time_tvfbc(1,i),Outtim,numtim,Mxprnt)
          endif
            call sorttime(time_tvfbc(1,i),Simtim,numtim,Mxprnt)
        enddo
      !enddo
      endif
      if (total_node_tvsfbc>0) then
      !do j=1,nctimes
	  do i=1,(total_time_tvsfbc+2)
	    if(timkod==0) then
            call sorttime(time_tvsfbc(1,i),Outtim,numtim,Mxprnt)
          endif
            call sorttime(time_tvsfbc(1,i),Simtim,numtim,Mxprnt)
        enddo
      !enddo
      endif
      
      if(kprob==3 .or. kprob==4) then
      if (total_node_tvcbc>0) then
      !do j=1,nctimes
	  do i=1,(total_time_tvcbc+2)
	    !if(timkod==0) then
          !  call sorttime(time_tvcbc(1,i),Outtim,numtim,Mxprnt)
          !endif
            call sorttime(time_tvcbc(1,i),Simtim,numtim,Mxprnt)
        enddo
      !enddo
      endif
      endif
      
      ! River
      if((timep+dt)<=dt) then
	    open(unit=90,file='river.dat')
          read(90,*) nnriver
          
          if(allocated(nriver)) deallocate (nriver)
          allocate(nriver(nnriver))
          
          max_nriver=0
          do i=1,nnriver
              read(90,*) nriver(i)
              if(nriver(i)>max_nriver) max_nriver=nriver(i)
              do j=1,nriver(i)
                  read(90,*)
              enddo
          enddo
          rewind(90)
	endif
      if(allocated(river)) deallocate (river)
      if(allocated(river_ic)) deallocate (river_ic)
      if(allocated(S0)) deallocate (S0)
      if(allocated(C0)) deallocate (C0)
      allocate(river(max_nriver,nnriver),
     & river_ic(max_nriver,nnriver),S0(max_nriver,nnriver),
     & C0(max_nriver,nnriver))
      read(90,*)
      do j=1,nnriver
          read(90,*) nriver(j)
	    ! Read data
          do i=1,nriver(j)
              read(90,*) river(i,j),river_ic(i,j),S0(i,j),C0(i,j)
          enddo
          !!! Sort the river from upstream to downstream !!!
          
          ! Replace IC
          do i=1,nriver(j)
              n=river(i,j)
              p(n)=river_ic(i,j)
              p1(n)=river_ic(i,j)
          enddo
      enddo
      close(90)
      
      ! Set dt < outtim(1)
      if(kprob/=1) then
        if(dt>Outtim(1)) then
          dt = Outtim(1)
        endif
        if(dt>Simtim(1)) then
          dt = Simtim(1)
        endif
      endif
      
      if(mponly==1 .and. myrank==0) then
        OPEN (4,FILE = 'hydrograph-temp')
        ! Printout Plot-Stress#.dat
        write(nstr,*) kct
        OPEN (2,FILE = "O-Plot-Stress"//trim(adjustl(nstr))//".dat")
      endif
C-----------------------------------------------------------------------
C     time loop starts here
C-----------------------------------------------------------------------
 100  CONTINUE                     !New time step
      nreduc = 0	! Number of time step reduced. If nreduc>=maxred, stop the whole program.
c     vol0=0.0	! Cumulative storage change.
C     Extrapolate the pressure head at time level k+1/2
C     PPP(I) = the solution at t-1
C     P1(I)  = the solution at t
      pmul = dt/dtp
	! dtp: previous dt. ! dt: time step difference. ! pmul: pressure head multiplier.
	
      DO i = 1 , Nnode
c	p(i)=p1(i)
        ! Seepage face bc 2015.10.09 start
        IF ( Kode(i)<1) then
        !IF ( Kode(i)/=1 ) then 	! If the node is not prescribed head node. 1=prescribed head, 0=prescribed flow or inside node.
        ! Seepage face bc 2015.10.09 end
            !P(i) = P1(i) + pmul*(P1(i) - Ppp(i))*0.5     ! Bug fixed Yu-Li 2019.05.14. This is Crank-Nicolson.
            P(i) = P1(i) + pmul*(P1(i) - Ppp(i))*(1-xif)  ! Should be this one.
	  endif
      ENDDO
      
      ! Time varying prescribed head/flux boundary condition. Added by Yu-Li Wang 2015.06.
      if (total_node_tvhbc>0) Call time_vary_prescribed_head_bc(P,P1,             ! Time varying prescribed head boundary condition. Added by Yu-Li Wang 2015.06.
     &      timep,dt,Nnode,
     &      col_tvhbc,
     &      total_time_tvhbc,total_node_tvhbc,node_number_tvhbc,     
     &      time_tvhbc,bc_tvhbc)
      if (total_node_tvfbc>0) Call time_vary_prescribed_flux_bc(Q,timep,       ! Time varying prescribed flux boundary condition. Added by Yu-Li Wang 2015.06.
     &      dt,Nnode,col_tvfbc,
     &      total_time_tvfbc,total_node_tvfbc,node_number_tvfbc,     
     &      time_tvfbc,bc_tvfbc)
      if (total_node_tvsfbc>0) Call time_vary_seepage_flux_bc(Q,       ! Time varying seepage flux boundary condition. Added by Yu-Li Wang 2015.06.
     &      q_seepage_bc,timep,dt,Nnode,col_tvsfbc,
     &      total_time_tvsfbc,total_node_tvsfbc,node_number_tvsfbc,     
     &      time_tvsfbc,bc_tvsfbc)
      ! End of time varying prescribed head/flux boundary condition. Added by Yu-Li Wang 2015.06.
      
      ! Estimate boundary head yuli 2017.10.16
      if(mponly/=1 .and. bchflag==1) 
     & call EstBCH_adjust(nnode,time,P,P1,kode,
     & ntBCH,BCH_node,BCHt)
      ! Estimate boundary head yuli 2017.10.16
      
      ! pmsic: store initial condition and boundary condition 
      !        in the form of pressure head.
      ! p and p1: store pressure head at node.
      ! Q: Save initial flux of the inside node (will not change during the iteration)
      !    and influx at the boundary.
      !    Currently, initial flux of the inside node are set to be zero in subroutine noddat().

C---------------------Retry point for 1) new iteration with reduced dt
 200  CONTINUE                        !2) solute transport
      iter = 0
      iconv = 0
 
      la = ntp + 1 ! Number of time step.
	
      ! Time varying prescribed conc. boundary condition.
      if(kprob==3 .or. kprob==4) then
          if (total_node_tvcbc>0) Call time_vary_prescribed_head_bc(
     &      Concp,Concpn,timep,dt,Nnode,
     &      col_tvcbc,
     &      total_time_tvcbc,total_node_tvcbc,node_number_tvcbc,     
     &      time_tvcbc,bc_tvcbc)
      endif
      ! End of time varying prescribed conc. boundary condition.
	
      IF ( kstdy==1 .and. ids>0 ) THEN
          do i=1,nsourc
            qnsour(i)=qsourc(i)
            
            ! Steady flow steady transport
            !cnsour(i)=csourc(i)
            
    !        ! Steady flow transient transport
    !        if(time-tracstarttime(i)>-1e-10 .and. 
    ! &          tracetime(i)-time>-1e-10) then
    !            cnsour(i)=csourc(i)
    !        else
    !            cnsour(i)=0.
    !        endif
          enddo
      endif
      
      IF ( kstdy==0 ) THEN ! kstdy: 1=steady state, 0=transient state.
        time = timep + dt
          !add by JX 2014, activate or deactivate source term
        if (ids>0) then     !! Time varying source term.
          do i=1,nsourc
            ! starttime <= time <= endtime
            !if(time-starttime(i)>-1e-10 .and. etime(i)-time>-1e-10) then
            ! starttime < time <= endtime
            if(time-starttime(i)>0.001*dt .and. 
     &         etime(i)-time>-0.001*dt) then
                qnsour(i)=qsourc(i)
                !cnsour(i)=csourc(i)
            else
                qnsour(i)=0.
                !cnsour(i)=0.
            endif
            if(kprob==3) qnsour(i)=qsourc(i) 
            
            if(kprob==3 .or. kprob==4) then
            ! steady transport
            !cnsour(i)=csourc(i)
            
            ! transient transport
            ! starttime <= time <= endtime
    !        if(time-tracstarttime(i)>-1e-10 .and. 
    ! &          tracetime(i)-time>-1e-10) then
            ! starttime < time <= endtime
            if(time-tracstarttime(i)>0.001*dt .and. 
     &         tracetime(i)-time>-0.001*dt) then
                cnsour(i)=csourc(i)
            else
                cnsour(i)=0.
            endif
            endif
          enddo 
        endif               !! End of time varying source term.
        
c*************************************************************
c	Added by Jim Yeh based on Ming Ye's modification on
c       mmoc3 the restart technique on 7/16/2002 to avoid
C       negative time step during the restart
c*************************************************************
        if(mponly==1) then
            IF ( (trim(adjustl(Title(1)))=='REST' ) .AND.  
     &(time>Simtim(simprint)) .AND. (timkod/=0.)  ) THEN
                time = Simtim(simprint)
                Title(1) = 'NULL'
            ENDIF
        endif
C****************End of modification***************************

C       if transient flow or transport is involved, print
C       the current simulation time
        if(mponly==1 .and. myrank==0) then
          WRITE (string,99005) la , time , dt
          CALL PRINTMESSAGE(string)
          CALL PRINTMESSAGE_5(trim(adjustl(string)))
c	  retlog = DlgSet (gdlg, IDC_EDIT,string , DLG_ADDSTRING )
c       WRITE(*,601) LA,TIME,DT
c       IF(NOUT.EQ.1.AND.(TIMKOD.EQ.0.OR.ABS(TIME-OUTTIM(NPRINT)).LE.
c       *0.01*DT)) WRITE(11,1108) TITLE,TIME,LA

          IF ( Nout==1 ) WRITE (11,1108) Title , time , la
        endif
        
        IF ( Kprob==3 ) then
            iconv = 1
            GOTO 400 !if this is steady flow, go to transprot
        endif
        
      ELSE  ! if steady state flow
        if(mponly==1 .and. myrank==0) then
            IF ( Nout==1 ) WRITE (11,1109) Title
        endif
c	      call PrintMessage("STEADY STATE SOLUTION")
      ENDIF

      vol=0.       !Change in storage between previous and current time.
      ! vol is not use in 300's matrix(). yu-li
C--   generate terms of matrix equation
 300  CONTINUE
      if(ModDims23==2) then
      CALL MATRIX(Cang,A,dt,B,Ids,Itschm,Kfltyp,Kode,kstdy,Lump,Mband,
     &            Nconct,Nelem,Nelsrc,Nnode,Nodmat,Nsourc,Ntotal,Nvar,P,
     &            Ppp,P1,Q,Qnsour,Sang,X,xi1,xi2,Y,iconv,qin,qout,qtot,
     &            vol,unconfined)
      else
          call MATRIX_3D(CC,A,B,DT,ICONV,IDS,KODE,KSTDY,LUMP,
     *  MBAND,NCONCT,NELEM,NELSRC,NNODE,NODMAT,Nsourc,NTOTAL,P,P1,
     &  Q,Qnsour,QTOT,X,XI1,XI2,Y,Z,ppp,itschm,qin,qout)
      
 	    !add bounday flux term
	    call addfluxboun(B,CC,nnode,q,nodmat,p1,x,y,z,KODE,nelem) 
      
	    !add source term (varying pumping rate)
          call SteadySource(B,Nsourc,nelsrc,Qnsour,nnode)
      endif
          
      !if(ModDims23==2) then
      !  DO i=1,total_node_tvfbc       !number of sources or sinks
      !    n = node_number_tvfbc(i,1)     ! n: Node number
      !    B(n) = B(n) + Q(n)*144             !add sink or source to the node
      !  ENDDO
      !else
      !  DO i=1,total_node_tvfbc       !number of sources or sinks
      !    n = node_number_tvfbc(i,1)     ! n: Node number
      !    B(n) = B(n) + Q(n)             !add sink or source to the node
      !  ENDDO
      !endif
      
      ! Estimate pumping yuli 2016.05.17
      ! Add estimated pumping rates into B matrix.
      if(mponly/=1) then
        if(pflag==1) call Matrix_EstPump_adjust(B,Nsourc,Nelsrc,
     &Qnsour,nnode,time,ntpump,p_node,pumpt,Iconv,Qtot,Qin,Qout,Dt)
      endif
      ! Root Uptake yuli 2017.01.24
      ! Add root uptake into B matrix.
    !  if(mponly==1) then
    !      call root_zzy(x,y,h,nnode,Gr,time,timep,
    ! & Iconv,Qtot,Qin,Qout,Dt,nodmat,nelem)
    !  endif
      
 
C--   incorporating prescribed head boundary conditions
      CALL SPECIFY(A,B,Itschm,Kode,Mband,Ndiag,Nnode,Ntotal,P)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Itschm,
     & P,p1,ppp,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver(j),river_ic(:,j),S0(:,j),C0(:,j),
     & 0,Q)
      enddo
      
      IF ( Itschm==1 ) THEN  !Picard
C--     Use Inocmplete Lower-Upper decomposition preconditioned Conjugate
C--     Gradient method (ILUCG) to solve the sparse system of equations
    !    CALL ILUCG(A,Decomp,B,Epsf,Locate,Mband,Nconct,Ndiag,Nnode,
    ! &             Ntotal,Pvec,Qvec,Rvec,Svec,Xvec,P,printmessage)    !JSC, P1 changed to P
        ! Orthomin
        CALL ILUCG901(A,B,Epsf,Locate,Mband,Nconct,Ndiag,Nnode,Ntotal,P)
        ! AGMG
        !call AGMG(A,B,Nconct,Mband,Nnode,Epsf,P)
        
        DO i = 1 , Nnode
          Ppp(i) = P(i)         !ppp stores the solution at I-1 (previous iteration)
          P(i) = B(i)           !p stores the new solution at I (current iteration)
          B(i) = P(i) - Ppp(i)
                              !B stores the change between I and I-1
        ENDDO
C-----------------------------------------------------------------------
C         The iteration loop for flow starts here
C-----------------------------------------------------------------------
 
      ELSE                    !Newton-Raphson
C--     determine new values of P(I) by (i) adding the head increment,
C--     B(I), if Newton scheme is used
        DO i = 1 , Nnode
          Ppp(i) = P(i) - P1(i)
                               !ppp stores the guess solution for the solver
        ENDDO
        
    !    unsat=.false.
    !    DO i = Nnode, 1 , -1
    !      if(p(i)<=0) then
    !          unsat=.true.
    !          exit
    !      endif
    !    ENDDO
    !    ! Horizontal unconfined aquifer
    !    if(Kfltyp==0 .and. unconfined==1)  unsat=.true.
    !    
    !    !unsat=.true.
    !    if(unsat) then
C--     Use Inocmplete Lower-Upper decomposition preconditioned Conjugate
C--     Gradient method (ILUCG) to solve the sparse system of equations
          CALL ILUCG(A,Decomp,B,Epsf,Locate,Mband,Nconct,Ndiag,Nnode,
     &             Ntotal,Pvec,Qvec,Rvec,Svec,Xvec,Ppp,printmessage)
    !    else
    !    ! Orthomin
    !    ! It seems that orthomin cannot deal with unsat flow well. Difficult to converge!! yuli 2017.01.20
    !    ! However, if deal with sat flow, Orthomin is much faster than ILUCG().
    !      CALL ILUCG901(A,B,Epsf,Locate,Mband,Nconct,Ndiag,Nnode,
    ! &                Ntotal,Ppp)
    !    ! Input A, B, ppp. Solve AX=B. Return solution X using B matrix.
    !    endif
        
        ! AGMG
        ! AGgregation-based algebraic MultiGrid
        ! 
        ! This solver is much faster than Orthomin
        !********************************************************************************
        !   If you use AGMG for research, please observe that your work benefits
        !   our past research efforts that allowed the development of AGMG.
        !   Hence, even if you do not see it directly, the results obtained thanks
        !   to the use of AGMG depend on the results in publications [1-3] below,
        !   where the main algorithms used in AGMG are presented and justified.
        !   It is then a normal duty to cite these publications (besides citing
        !   AGMG itself) in any scientific work depending on the usage of AGMG,
        !   as you would do with any former research result you are using.
        !
        ! [1] Y. Notay, An aggregation-based algebraic multigrid method,
        !    Electronic Transactions on Numerical Analysis, vol. 37, pp. 123-146, 2010
        !
        ! [2] A. Napov and Y. Notay, An algebraic multigrid method with guaranteed
        !    convergence rate, SIAM J. Sci. Comput., vol. 34, pp. A1079-A1109, 2012.
        !
        ! [3] Y. Notay, Aggregation-based algebraic multigrid for convection-diffusion
        !    equations, SIAM J. Sci. Comput., vol. 34, pp. A2288-A2316, 2012.
        !********************************************************************************
        !
        ! Yu-Li 2019.04.05
        ! PARDISO() is turned off in dagmg.f90.
        ! This is because some of the arrays are not allocated.
        ! 
        ! Not sure why they won't affect the results.
        !
        ! Generated Interface Checking (Fortran > Diagnostics > Check Routine Interfaces) is off to avoid bugs.
        !--------------------------------------------------------------------------------
        !call cpu_time(time_start)
        
        ! It seems that AGMG is not stable when the ratio of grid width is not close to 1.
        ! Under this situation, orthomin is better.
        !if(ForParaFlag==0) then
        !  call AGMG(A,B,Nconct,Mband,Nnode,Epsf,ppp) !!! Need to check unsat. yuli
        !else
        !  call AGMGpara(A,B,Nconct,Mband,Nnode,Epsf,nprocs,myrank)
        !endif
        !call cpu_time(time_end)
        !write(*,*) time_end-time_start,'sec'
        
        DO i = 1 , Nnode
          Ppp(i) = P(i)          !ppp stores the solution at I-1 (previous iteration)
          P(i) = P(i) + B(i)     !p storeg the new solution at I (current iteration)
        ENDDO
      ENDIF
      
      !iconv = 1       ! Linear
      !iter=2          ! Linear
      !epslon=0        ! Linear
      !epsln1=9999     ! Linear
      iter = iter + 1
C-------------------------Test for convergence--------------------------
      IF ( iter/=1 ) THEN      !if iteration is greater than 1.  ===! Why iter need >1 not >0? yu-li 2015.11.20=== 
      ! Linear, skip to speed up.
        epslon = 0.
        DO i = 1 , Nnode
          aa = ABS(B(i))         !B(I)= the change in head between iteration.
          IF ( aa>=epslon ) THEN	! Find out the maximum change in head between two iterations.
            epslon = aa
            nmax = i
          ENDIF
        ENDDO
        if(mponly==1 .and. myrank==0) then
        IF ( Nout==1 .AND.
     &       (timkod==0. .OR. ABS(time - Outtim(nprint))<=0.001*dt) )
     &       WRITE (11,1110) iter , epslon , nmax
        endif
 
 
        IF ( epslon<=Tol ) THEN	! If the change in head between two iterations < tolerance, the solution converges.
C---If    solution converges
          iconv = 1
	         !to start new iteration
C-----------------------------------------------------------------------
C         End of iteration loop
C-----------------------------------------------------------------------
 
 
C---HEAD  SOLUTION CONVERGES
C--       determine boundary fluxes and the velocity field
 
          ! Skip the flux calculations to reduce the comp. time.
          !if(kprob==3 .or. kprob==4) then
              if(ModDims23==2)
     &    CALL INFLUX(Angnrm,A,B,Bq,Cang,Decomp,Epsv,Kfltyp,Kode,Locate,
     &                Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,P,
     &           Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     &           unconfined)
              if(ModDims23==3)
     &    call influx3D(A,CC,EPSV,KODE,LOCATE,MBAND,NCONCT,NDIAG,
     *	        NELEM,NNODE,NODMAT,NTOTAL,p,
     *			Q1,Q2,Q3,X,Y,Z,ForParaFlag,nprocs,myrank)
          !endif
          
          if(ModDims23==2) CALL MOIST(Nelem,Nnode,Nodmat,P,Te,Tn)
          if(ModDims23==3) CALL MOIST_3D(Nelem,Nnode,Nodmat,P,Te,Tn)
                                              !needed for element moisture
	         !and solute transport in unsat
	         
	         ! Tn: moisture (volumetric water content) on node.
	         ! Te: moisture (volumetric water content) on element center.
	         ! Q: Save initial flux of the inside node (will not change during the iteration)
	         !    and influx at the boundary.
	         !    Currently, initial flux of the inside node are set to be zero in subroutine noddat().
	         ! Q: influx at the boundary.
	         !    +ive: into the domain.
	         !    -ive: out of the domain.
               ! Q1: flux at x direction at node.
               !    +ive: +ive x axis.
	         !    -ive: -ive x axis.
               ! Q2: flux at y direction at node.
               !    +ive: +ive y axis.
	         !    -ive: -ive y axis.
          
          ! Check Peclet number
          !call Peclet(nnode,nelem,nodmat,Q1,Q2,x,y,time)
          ! Check Courant number
          !call Courant()
	
          ! Printout recharge from the prescribed head boundary
          !if(timep<=0) then
          !    open(777,file='recharge.dat')
          !else
          !    open(777,file='recharge.dat',ACCESS='APPEND')
          !endif
          !do i=1,nnode
          !    if(kode(i)==1) write(777,*) time,Q(i)
          !enddo
          !close(777)
          
      ! Shallow Water Equation
      ! Add velocity to river node
      do j=1,nnriver
          call ShallowWater2_u(nnode,q1,q2,q3,x,y,z,ModDims23,
     & river(:,j),nriver(j),river_ic(:,j),S0(:,j),C0(:,j),Q)
      enddo
          !q1(:)=0
          !q2(:)=0
          !q1(900:930)=1
          !q1(931:961)=1
          !q1(:)=1
	
	!! Seepage face bc 2015.10.09 start    
	! Check seepageface BC condition    
      call seepageface_bc(q_seepage_bc,ichecknow_seepage,Nnode,kode,p,Q)
       
      ! Check whether iterate or not.
      if(ichecknow_seepage==1 .and. ichecknow_num <= 10) then
        p_seepage_criteria = 0
        q_seepage_criteria = 0
        do i=1,nnode
            p_seepage_criteria = 
     &         p_seepage_criteria + (p(i) - p_seepage_previous(i))**2
            q_seepage_criteria = 
     &         q_seepage_criteria + (Q(i) - q_seepage_previous(i))**2
        enddo
        p_seepage_criteria = p_seepage_criteria / nnode
        q_seepage_criteria = q_seepage_criteria / nnode
      
        if (p_seepage_criteria>0.1 .or. q_seepage_criteria>0.1) then
            ichecknow_seepage = 1
            p_seepage_previous(:) = p(:)
            q_seepage_previous(:) = Q(:)
            ichecknow_num = ichecknow_num + 1
        else
            ichecknow_seepage = 0
            ichecknow_num = 0
        endif
      else
        ichecknow_seepage = 0
        ichecknow_num = 0
      endif
      
      ! Redo the forward for new boundary type. 
      if (ichecknow_seepage==1) then
          ichecknow_seepage=0
          goto 200
      endif
      !! Seepage face bc 2015.10.09 end
	    
	  
	    
	    
	    
	    
c
c         if flow is steady and transport is transient modified by Jim
c         Yeh  3/22/03 to correct some incorrect loops
c
          IF ( Kprob==3 .AND. kstdy==1 ) THEN
                                         !if steady flow and transient transport
            if(mponly==1 .and. myrank==0) then
                IF ( Nout==1 ) WRITE (11,1112) (i,P(i),i = 1,Nnode)
                IF ( Nout==1 ) WRITE (11,1113)
     &                                 (Nodb(i),Q(Nodb(i)),i = 1,Nbndry)
            endif
            kstdy = 0
            GOTO 200            !Set up time for run transient solute transport
          ENDIF
          GOTO 400		! The solution converges, go to 400 and check solute transport.
        ENDIF
 
C---If  solution does not converge
        IF ( kstdy==1 ) THEN   !If it is a steady flow
          IF ( iter<Itermx .AND. epslon<=1.0E+30 ) GOTO 300  !return to the beginning of the iteration loop
																							!to start new iteration
          GOTO 500		!Give-up due to 1. number of iteration reaches maximum allowable iteration times.
								!       2. the change in head between two iterations is too huge (epslon > 1.0E+30). 
 
        ELSE                     !If transient flow
          IF ( nreduc>=maxred ) GOTO 500                     !Give-up
          IF ( iter>=Itermx .OR. (iter>2 .AND. epslon>2.*epsln1) ) THEN	! Determine whether time-step size should reduce to half or not.
			!call printmessage( 'Does not converge! Try small dt.')
			!return
            dt = 0.5*dt          !reduce time-step size to half
            nreduc = nreduc + 1
            DO in = 1 , Nnode
              Ppp(in) = P1(in)   !ppp=solution from previous iteration
              P(in) = P1(in)   !p=new guess solution
            ENDDO
            if(mponly==1 .and. myrank==0) then
                if ( nout==1 ) WRITE (11,1111) dt
 1111           FORMAT (/,' TIME STEP REDUCED BY HALF TO ',E13.6,/)
            endif
           GOTO 200           !New iteration with the reduced time-step size
          ENDIF
        ENDIF
        epsln1 = epslon
      ENDIF
c--------------------------END OF CONVERGENCE TEST----------------------
      GOTO 300                !return to the beginning of the iteration loop
 
 
 
C---------------SOLUTE TRANSPORT SIMULATION SECTION----------------------------
 ! The solution converges, go to 400 and check solute transport. 
 400  CONTINUE                        !If solute transport simulation is needed.
      IF ( Nconc==Nnode ) THEN
          ! Yu-Li added 2018.08.30
          ! Add source and sink term
          IF(IDS>0) THEN
              DO I=1,NSourC
                  NELM=NELSRC(I)
                  IF(QnSour(I)>0.) then ! If injection well, fix solute concentration.
                    KODEC(NELM)=1
                      !Concpn(NELM)=CnSour(I) ! Yu-Li corrected 2018.08.30
                      Concp(NELM)=CnSour(I) ! Yu-Li corrected 2018.08.30
                  elseif(QnSour(I)<=0.) then ! If extraction, let the program computes concentration and flux automatically.
                      KODEC(NELM)=0
                  endif
              enddo
          ENDIF
          ! Yu-Li added 2018.08.30
              
          ! Advection
          ! Input Concp, return Concpn.
          IF(Iflag==1) then
    !          if(ModDims23==2) 
    ! & CALL MOVE(AK3,Concp,Concpn,dt,Kodec,Nelem,Nnode,
    ! &                            Nodel,Nodmat,Q1,Q2,Tn,X,Y)
              if(ModDims23==2) 
     & CALL MOVE2(AK3,Concp,Concpn,dt,Kodec,Nelem,Nnode,
     & Locate,Nodel,Nodmat,Q1,Q2,Tn,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
              
          KN=0 ! DNAPL
    !      if(ModDims23==3) 
    ! & CALL MOVE_3D(Concpn,Concp,DT,Kodec,NELEM,
    ! * NNODE,NODMAT,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN)
          if(ModDims23==3) 
     & CALL MOVE2_3D(Concpn,Concp,DT,Kodec,NELEM,
     * NNODE,NODMAT,Locate,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          !Concpn=Concp
              
          ! River
          ! Track conc. of river node along the river
          do i=1,nnriver
              do j=nriver(i),2,-1
                  n=river(j,i) ! River node
                  
                  tmp=sqrt(q1(n)**2+q2(n)**2) ! velocity
                  dist=tmp*dt
                  
                  x1=x(n)
                  y1=y(n)
                  
                  ! Find nearest upstream node
                  do k=j-1,1,-1
                      m=river(k,i) ! River node, upstream
                      
                      x2=x(m)
                      y2=y(m)
                      dist2=sqrt((x1-x2)**2+(y1-y2)**2)
                      if(dist<dist2) exit
                  enddo
                  
                  ! Update the conc.
                  if(k==0) then
                      Concpn(n)=Concp(m)
                  else
    !                 Concpn(n)=Concp(m) ! Can change to interpolation
                      mm=river(k+1,i)
                      dist3=sqrt((x1-x(mm))**2+(y1-y(mm))**2)
                      Concpn(n)=(Concp(m)-Concp(mm))/(dist2-dist3)*
     & (dist-dist3)+Concp(mm)
                  endif
              enddo
          enddo
              
          endif
                                        !If mmoc is used, otherwise FEM
c Modified by jianwei xiang for concentration source 10/7/2004
c modified by Jianwei xiang for can't use flux boundry 
        
        ! Add source and sink term
        ! yuli mo, not sure start
        !IF ( sumkd/nmat<1.E-4 ) THEN ! yuli mo, not sure. move to nuli.f 4208
		!	IF(IDS>0 .AND. LA==1) THEN
		!		DO I=1,NSourC
		!			IF(QnSour(I)<=0.) GO TO 140
		!			NELM=NELSRC(I)
		!			!NUS=4
		!			!IF(NODMAT(NELM,4).EQ.0) NUS=3
		!			!DO K=1,NUS
		!			!	NODE=NODMAT(NELM,K)
		!			!	KODEC(NODE)=1
		!			!     Concpn(NODE)=CSourc(I)
        !              	KODEC(NELM)=1
		!			     Concpn(NELM)=CnSour(I)
		!			!enddo
!140				enddo
		!	ENDIF
              ! Yu-Li deleted 2018.08.30
			!IF(IDS>0) THEN
			!	DO I=1,NSourC
			!	    NELM=NELSRC(I)
			!		IF(QnSour(I)>0.) then ! If injection well, fix solute concentration.
              !          KODEC(NELM)=1
			!		    Concpn(NELM)=CnSour(I)
			!		elseif(QnSour(I)<=0.) then ! If extraction, let the program computes concentration and flux automatically.
			!		    KODEC(NELM)=0
			!		endif
			!	enddo
              !ENDIF
              ! Yu-Li deleted 2018.08.30
	 ! yuli mo, not sure end
c end of modification
        
          !sumkd=0 !!!
          IF ( sumkd/nmat<1.E-4 ) THEN
              ! Advection dominated neglect dispersion.
              DO i = 1 , Nnode
                  Conc(i) = Concpn(i)
                  Concp(i) = Conc(i)
              ENDDO
          ELSE
            ! Input Concp,Concpn,Cs, return Conc and Concp.
            ! Conc and Concp store the same values after return.
            ! Cs is the conc. stored in the immobile zone? yu-li
		    AdjFlag=0 ! Can move adjoint src out.
              if(ModDims23==2) 
     & CALL CONCNT(A,B,Conc,Concp,Concpn,Cs,Decomp,dt,Epsc,
     & Kfltyp,Kodec,Kprob,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,
     & Nodmat,Ntotal,Pvec,Qvec,Q1,Q2,Rvec,Solflx,Svec,Te,
     & X,Xic,Xvec,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,0)
	        !Solve dispersive part
              ! Input CP,C1Temp,Cs,return C and C1Temp.
              ! C and C1Temp store the same values after return.
              
              ! BLC is conc. balance, should be around zero
		    AdjFlag=0 ! Can move adjoint src out.
              if(ModDims23==3) 
     & call CONCNT_3D(A,B,BLC,Conc,Concpn,PULSE,CS,Concp,DT,EPSC,
     * Kodec,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,
     * NODMAT,NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,X,XIC,Y,Z,
     * KN,
     * AdjFlag,lochdata,LA,samptime,LocType,
     & ForParaFlag,nprocs,myrank)
          ENDIF
      ENDIF
      
c---------------END OF SOLUTE TRANSPORT SIMULATION------------------------------
 
 
 
c---------------CALCULATE MASS BALANCE ERROR FOR FLOW--------------------------
      vol = 0.	! vol: storage volume.
c     IF(KPROB.EQ.2.OR.KPROB.EQ.4) THEN  !If flow is transient
C-------Calculate mass balance error
c-------calculate change in storage at this time step
      ! Linear, skip to speed up.
      !!! Need to consider the flux on the head and unit gradient boundaries !!! yuli 2020.04.09
    !  if(ModDims23==2) 
    ! & CALL MATRIX(Cang,A,dt,B,Ids,Itschm,Kfltyp,Kode,kstdy,Lump,Mband,
    ! &            Nconct,Nelem,Nelsrc,Nnode,Nodmat,Nsourc,Ntotal,Nvar,P,
    ! &            Ppp,P1,Q,Qnsour,Sang,X,xi1,xi2,Y,iconv,qin,qout,qtot,
    ! &            vol,unconfined)
    !  if(ModDims23==3) 
    ! & call MATRIX_3D(CC,A,B,DT,ICONV,IDS,KODE,KSTDY,LUMP,
    ! *  MBAND,NCONCT,NELEM,NELSRC,NNODE,NODMAT,Nsourc,NTOTAL,P,P1,
    ! &  Q,Qnsour,QTOT,X,XI1,XI2,Y,Z,ppp,itschm,qin,qout)
      
      ! Estimate pumping yuli 2016.05.17
      ! Add estimated pumping rates into B matrix.
      if(mponly/=1) then
        if(pflag==1) call Matrix_EstPump_adjust(B,Nsourc,Nelsrc,
     &Qnsour,nnode,time,ntpump,p_node,pumpt,Iconv,Qtot,Qin,Qout,Dt)
      endif
      ! Root Uptake yuli 2017.01.24
      ! Add root uptake into B matrix.
    !  if(mponly==1) then
    !      call root_zzy(x,y,h,nnode,Gr,time,timep,
    ! & Iconv,Qtot,Qin,Qout,Dt,nodmat,nelem)
    !  endif
 
      vol0 = vol0 + vol          !vol0 = cumulative change in storage
      IF ( abs(qtot) < dalta ) err = 0.     !qtot = cumulative net flow
      IF ( abs(qtot) > dalta ) err = (vol0 - qtot)/qtot*100.
C
C     print hydrographs or concentration breakthrough curves at
C     desired simulation steps to files
C
      if(mponly==1 .and. myrank==0) then
        IF ( timkod==0 .or. ABS(time - Outtim(nprint))<=0.001*dt ) THEN
            IF ( Idhead>0 ) then
              if(kfltyp==0) then
                IF ( Kprob==3 .OR. Kprob==4 ) THEN    !if transient solute transport
                    WRITE (4,99004) time,
     &              (P(Nodhead(i)),P(Nodhead(i)),
     &              Q1(Nodhead(i)),Q2(Nodhead(i)),Tn(Nodhead(i)),
     &              Conc(Nodhead(i)),i = 1,Nhead)
       ! time,pressure head,total head,fluxx,fluxy,moisture(water content),solute conc.,solute flux
                else 
                    WRITE (4,99004) time,
     &              (P(Nodhead(i)),P(Nodhead(i)),
     &              Q1(Nodhead(i)),Q2(Nodhead(i)),Tn(Nodhead(i)),
     &              i = 1,Nhead)
                endif
              else
                IF ( Kprob==3 .OR. Kprob==4 ) THEN    !if transient solute transport
                    WRITE (4,99004) time,
     &              (P(Nodhead(i)),P(Nodhead(i))+z(Nodhead(i)),
     &              Q1(Nodhead(i)),Q2(Nodhead(i)),Tn(Nodhead(i)),
     &              Conc(Nodhead(i)),i = 1,Nhead)
       ! time,pressure head,total head,fluxx,fluxy,moisture(water content),solute conc.,solute flux
                else 
                    WRITE (4,99004) time,
     &              (P(Nodhead(i)),P(Nodhead(i))+z(Nodhead(i)),
     &              Q1(Nodhead(i)),Q2(Nodhead(i)),Tn(Nodhead(i)),
     &              i = 1,Nhead)
                endif
              endif
            endif
        endif
      endif
 
C-----------------------------------------------------------------------
C     print results at desired times
C-----------------------------------------------------------------------
C	ADd recover support
!	if 	(ABS(time - recovertime)<0.01*dt ) then
!		do i=1, Nsourc
!			Qsourc(i)=0.0
!		enddo
!	endif
      IF ( timkod==0 .or. kprob==1) THEN  !if output is needed at each time step
        if(mponly==1 .and. myrank==0) then
            if(nout==1) then
                WRITE (11,1127) qin , qout
                WRITE (11,1128) qtot
                WRITE (11,1129) vol0
                WRITE (11,1130) err
            endif
 1127       FORMAT (/,' CUMULATIVE INFLOW            = ',E13.5,/,
     &              ' CUMULATIVE OUTFLOW           = ',E13.5)
 1128       FORMAT (' CUMULATIVE NET FLOW          = ',E13.5)
 1129       FORMAT (' CUMULATIVE CHANGE IN STORAGE = ',E13.5)
 1130       FORMAT (' MASS BALANCE ERROR (FLOW)    = ',E13.5," %"/)
          if(validationFlag==0) then    ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
          if(ModDims23==2) 
     & CALL OUTPUT(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,Q,Q1,Q2,
     &            Tn,X,Y,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,p1)  !JSC, add kfltyp    print initial conditions
          if(ModDims23==3) 
     & CALL OUTPUT_3D(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,
     & Q,Q1,Q2,Q3,Tn,X,Y,z,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,
     & p1)
    !  CALL OUTPUT2(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,Q,Q1,Q2,
    ! &            Tn,X,Y,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,p1)
    !      if(ModDims23==2) 
    ! & CALL OUTPUT_paraview(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,
    ! & Q,Q1,Q2,Tn,X,Y,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,p1,kct)
	    endif ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
	      if(mreadh.eq.1)then
                open(unit=98,file='pm.dat')
                do i=1,nnode
                    read(98,*) xtrash,ytrash,pms(i,la),tn(i)
                enddo
                ! Plot well location in geometry form.
               call well_tecplot_geometry_1(Nelsrc,Nsourc,Nodhead,Nhead,
     &              x,y,Nnode,idhead,
     &              ids,2)
                close(2) ! plot.dat
                close(4) ! hydrograph-temp
                close(98)
                return
            endif 
        endif
        
        stime=0.
        if(mponly .ne. 1) then
          if(PertAdj==1) then
          do i=1,nnode
              pms(i,la)=p(i)
              Q1ms(i,nprint)=Q1(i) ! Added by yu-li 2016.07
              Q2ms(i,nprint)=Q2(i) ! Added by yu-li 2016.07
              Q3ms(i,nprint)=Q3(i) ! Added by yu-li 2016.07
              tnms(i,nprint)=tn(i) ! Added by yu-li 2016.07
          enddo
          if(kprob==3 .or. kprob==4) then
              do i=1,nnode
                  cms(i,la)=Conc(i)
              enddo
          endif
          endif
          
          ! Record p, Q1, Q2, tn at observed time/well into hdatait.
          call sample_h(nnode,nhwdata,ndb,maxnhwdata,kprob,dt,
     * hdata,timehdata,p,Q1,Q2,Q3,tn,Conc,stime,porw,hdatait,ModDims23)
          !	add breakthrough pressure curves (BPC)
!         call sampleBPC(nnode,nelem,nodmat,pms,hdata,nhwdata,lhdata,
!      + porw,hdatait,ndb,nts,pmsic,la,DT,maxnhwdata)
!	sample the zeroth moment
!	    call SampleMoment(nnode,nelem,nodmat,pms,hdata,nhwdata,
!     + lhdata,porw,hdatait,ndb,nts,pmsic,la,dt,0,maxnhwdata)
!	sample the first moment
!	    call SampleMoment(nnode,nelem,nodmat,pms,hdata,nhwdata,
!     + lhdata,porw,hdatait,ndb,nts,pmsic,la,dt,1,maxnhwdata)
        endif
        
        nprint = nprint + 1
      ELSE                   !if output is required at desired time steps
        if(mponly .ne. 1) then
          if(PertAdj==1) then
          do i=1,nnode
            pms(i,la)=p(i)
          enddo
          if(kprob==3 .or. kprob==4) then
              do i=1,nnode
                  cms(i,la)=Conc(i)
              enddo
          endif
          endif
        endif
	  !IF ( ABS(time - Outtim(nprint))>0.001*dt ) GOTO 500  !go to next time step
	  IF ( ABS(time - Outtim(nprint))>(10**-13)*dt ) GOTO 500  !go to next time step
        if(mponly==1 .and. myrank==0) then
            if(myrank==0) then
            if(nout==1) then
                WRITE (11,1127) qin , qout
                WRITE (11,1128) qtot
                WRITE (11,1129) vol0
                WRITE (11,1130) err
            endif
            endif
          if(validationFlag==0) then    ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
          if(ModDims23==2) 
     & CALL OUTPUT(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,Q,Q1,Q2,
     &        Tn,X,Y,iprint,Nelem,time,Nodmat, kfltyp,nout,timep,p1)  !JSC, add kfltyp  !print at desired time
          if(ModDims23==3) 
     & CALL OUTPUT_3D(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,
     & Q,Q1,Q2,Q3,Tn,X,Y,z,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,
     & p1)
    !  CALL OUTPUT2(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,Q,Q1,Q2,
    ! &            Tn,X,Y,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,p1)
    !      if(ModDims23==2) 
    ! & CALL OUTPUT_paraview(Conc,Kprob,Nodb,Nconc,Nnode,Nout,Nbndry,P,
    ! & Q,Q1,Q2,Tn,X,Y,iprint,Nelem,time,Nodmat,kfltyp,nout,timep,p1,kct)
	    endif ! Validation using estimated K and Ss field. ! Added by yu-li 2015.09.20
	  endif
	  
        stime=time
        if(mponly .ne. 1) then
          if(PertAdj==1) then
          do i=1,nnode
              Q1ms(i,nprint)=Q1(i) ! Added by yu-li 2016.07
              Q2ms(i,nprint)=Q2(i) ! Added by yu-li 2016.07
              Q3ms(i,nprint)=Q3(i) ! Added by yu-li 2016.07
              tnms(i,nprint)=tn(i) ! Added by yu-li 2016.07
          enddo
          endif
          
          ! Record p, Q1, Q2, tn at observed time/well into hdatait.
          call sample_h(nnode,nhwdata,ndb,maxnhwdata,kprob,dt,
     * hdata,timehdata,p,Q1,Q2,Q3,tn,Conc,stime,porw,hdatait,ModDims23)
          
          !	add breakthrough pressure curves (BPC)
!         call sampleBPC(nnode,nelem,nodmat,pms,hdata,nhwdata,lhdata,
!      + porw,hdatait,ndb,nts,pmsic,la,DT,maxnhwdata)
!	sample the zeroth moment
!	    call SampleMoment(nnode,nelem,nodmat,pms,hdata,nhwdata,
!     + lhdata,porw,hdatait,ndb,nts,pmsic,la,dt,0,maxnhwdata)
!	sample the first moment
!	    call SampleMoment(nnode,nelem,nodmat,pms,hdata,nhwdata,
!     + lhdata,porw,hdatait,ndb,nts,pmsic,la,dt,1,maxnhwdata)
        endif
        
        dt = dtold           !reset dt to old dt after print at outime.
C--     if number of iterations are less than 5, DT is multiplied by
C       DTMUL ITER is put equal to 6 to avoid increasing the value of
C       DT whenever DT has to be adjusted for getting a printout at
c	       desired time.
        !IF ( Kprob/=3 ) iter = 6 ! Yu-Li delete 2019.01.23
                              ! see one above lable 9
         nprint = nprint + 1
      ENDIF
c
c     Add this section to write fe connection information to plot.dat
c     for tecplot software which needs this info for triangular elements
c     (Jim Yeh, 10/1995)
c
      if(mponly==1 .and. myrank==0) then
      ! Modified for the mix mesh. yu-li
      IF ( iprint==0 ) THEN
          if(ModDims23==2) then
            do n=1,nelem
              !nus=4
              !IF(NODMAT(N,3).EQ.NODMAT(N,4)) NUS=3
              !if(nus==4) then
              !    WRITE (2,'(4(1xi7))') (Nodmat(n,k),k = 1,4)
              !elseif(nus==3) then
              !    WRITE (2,'(4(1xi7))') (Nodmat(n,k),k = 1,4)
              !endif
              WRITE (2,'(4(1xi7))') (Nodmat(n,k),k = 1,4)
            enddo
          else
            do n=1,nelem
              nus=8
              IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
              IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
              if(nus==8) then
                  WRITE (2,'(8(1xi7))') (Nodmat(n,k),k = 1,8)
              elseif(nus==6) then
                  WRITE (2,'(8(1xi7))') 
     & Nodmat(n,1),Nodmat(n,2),Nodmat(n,3),Nodmat(n,3),
     & Nodmat(n,4),Nodmat(n,5),Nodmat(n,6),Nodmat(n,6)
              elseif(nus==4) then
                  WRITE (2,'(8(1xi7))') 
     & Nodmat(n,1),Nodmat(n,2),Nodmat(n,3),Nodmat(n,3),
     & Nodmat(n,4),Nodmat(n,4),Nodmat(n,4),Nodmat(n,4)
              endif
            enddo
          ENDIF
      ENDIF
      iprint = iprint + 1
      endif

C--------------------------- set up new time step---------------------------
 500  CONTINUE
      ntp = la
	! ntp: previous nt. ! nt: number of time step.
      dtp = dt
	! dtp: previous dt. ! dt: total_simulation_time(t+1) - total_simulation_time(t).
      timep = time	! timep: previous total simulation time. ! time: total simulation time.
	
	if(mponly .ne. 1) fortime(la)=time
      if(mponly .ne. 1) nfor=la ! Number of forward time steps.
	
      IF ( epslon>Tol ) THEN  ! If the solution does not converge.
              if(mponly==1 .and. myrank==0) then
              CALL PRINTMESSAGE("  ")
              WRITE (string,*) 'Stress ',kct
              CALL PRINTMESSAGE(string)
              CALL PRINTMESSAGE("****SOLUTION DOES NOT CONVERGE!****")
              CALL PRINTMESSAGE("  ")
              !CALL PRINTMESSAGE_5("  ")
              !WRITE (string,*) 'Stress ',kct
              !CALL PRINTMESSAGE_5(string)
              !CALL PRINTMESSAGE_5("****SOLUTION DOES NOT CONVERGE!****")
              !CALL PRINTMESSAGE_5("  ")
                  IF ( Nout==1 ) WRITE (11,1115)
                  ! Plot well location in geometry form.
                      call well_tecplot_geometry_1(Nelsrc,Nsourc,
     &Nodhead,Nhead,x,y,Nnode,idhead,ids,2)
                  close(2) ! plot.dat
                  close(4) ! hydrograph-temp
              endif
          RETURN
      ENDIF
	
	
C--   if this is a steady state flow simulation,
C     or the maximum time is up, get out of the time loop
      if(mponly==1) then
        IF ( kstdy==1 .OR. ABS(time - tmax)<=.001*dt ) then
            if(myrank==0) then
            ! Plot well location in geometry form.
            call well_tecplot_geometry_1(Nelsrc,Nsourc,Nodhead,Nhead,
     &              x,y,Nnode,idhead,
     &              ids,2)
            close(2) ! plot.dat
            close(4) ! hydrograph-temp
            endif
	      return
	  endif
	else ! Else of if(mponly==1) then
	  if (kstdy.eq.1) return
        if (abs(time-tmax).le. .001*DT) return
      endif ! End of if(mponly==1) then

      
      !IF ( Kprob==3 ) kstdy = 1 ! yu-li added 2015.11.16
      if(dtoldFlag == 1) then
        dtoldFlag = 0
        dt = dtold           !reset dt to old dt after simulate at simtime.
      endif
      IF (iter < 5) dt = dtmul*dt
      !if (dt < dtMin) dt = dtMin ! yu-li added 2016.01.12
      IF (dt > dtmax) dt = dtmax
 
C--   save the current head values in P1 as the head values at the
C--   previous time step for the next time step simulation
 
      DO n = 1 , Nnode
        Ppp(n) = P1(n)          !solution at t-1
        P1(n) = P(n)            !solution at t
      ENDDO
 
        if (time >= (Simtim(simprint)-0.001*dt)) simprint = simprint + 1
        IF ( Simtim(simprint)>tmax ) Simtim(simprint) = tmax
        IF ( time + dt>(Simtim(simprint)-0.001*dt) .and. 
     &       simprint<=numtim) THEN
          dtold = dt
          dt = Simtim(simprint) - time
          dtoldFlag = 1
        ENDIF
      IF ( (time + dt)>tmax ) dt = tmax - time
      IF ( Kprob/=3 ) GOTO 100
      GOTO 200
C-----------------------------------------------------------------------
C     end of time loop
C-----------------------------------------------------------------------
99001 FORMAT (4E20.12E3)
99002 FORMAT (I20,3E20.12)
99003 FORMAT (20A4)
99004 FORMAT (<Nhead*7+1>E25.15)
99005 FORMAT ('TIME STEP= ',I10,3X,'TIME = ',E12.6,3X,'DEL T = ',E12.6)
 1106 FORMAT ('0',20A4,//,' NUMBER OF NODAL POINTS------- ',I10,/,
     &        ' MAX NODES JOINT TO ONE NODE-- ',I10,/,
     &        ' NUMBER OF ELEMENTS----------- ',I10,/,
     &        ' NUMBER OF MATERIALS---------- ',I10,/,
     &        ' ITERATION SCHEME------------- ',A10,/,
     &        ' MAX NUMBER OF ITERATIONS----- ',I10,/,
     &        ' TOLERANCE-------------------- ',E10.3,/,
     &        ' SCHEME FOR STORAGE TERMS----- ',A10,/,
     &        ' SPATIAL WEIGHT FOR K AND C--- ',A10,/,
     &        ' TIME WEIGHTING FACTOR (FLOW)- ',F10.2,/,
     &        ' TIME WEIGHTING FACTOR (CONC)- ',F10.2,//)
 1107 FORMAT (' TIME INCREMENT: DELT--------- ',E10.3,/,
     &        ' MAX. TIME INCREMENT --------- ',E10.3,/,
     &        ' MAX. REDUCTIONS OF DT ------- ',I10,/,
     &        ' TIME INCREMENT MULTIPLIER --- ',E10.3,/,
     &        ' MAX. SIMULATION TIME PERIOD - ',E10.3,//)
 1108 FORMAT (//,20X,20A4,/,20X,'TIME =',E13.5,5X,'TIME STEP =',I10)
 1109 FORMAT (////,20X,20A4,//,20X,'STEADY STATE FLOW SOLUTION',//)
 1110 FORMAT (' MAXIMUM CHANGE IN PRESSURE HEAD DURING ITERATION',I3,
     &        ' WAS',E13.5,' AT NODE',I6)
 1112 FORMAT (////,'0',6('  NODE   PRESS HEAD  '),///,6(I6,E14.5,2X))
 1113 FORMAT (///,' DISCHARGE VALUES AT BOUNDARY NODES --',///,
     &        6('  NODE    DISCHARGE  '),//,6(I6,E15.5,1X))
 1114 FORMAT (///,' CUMULATIVE INFLOW INTO SYSTEM IS =',E13.5//,
     &        ' PERCENT ERROR IN MASS BALANCE IS =',E13.5)
 1115 FORMAT (//,' ***** PROBLEM!!  solution does not converge *****',
     &        //)
      END SUBROUTINE MAINSB
!*==mass.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004


C***********************************************************************
C-- this subroutine computes the moisture stored in the domain from the
C-- pressure values at the nodes
C***********************************************************************
 
      SUBROUTINE MASS(Kfltyp,Nelem,Nnode,Nodmat,P,Tn,Store,X,Y)
      use material
	IMPLICIT NONE
!*--********************************************************************
!A INPUT  - KFLTYP
!A INPUT  - NELEM
!A INPUT  - NNODE
!A INPUT  - NODMAT
!A INPUT  - P
!A OUTPUT - TN
!A OUTPUT - STORE
!A INPUT  - X
!A INPUT  - Y
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       SE
! called by   ** NOTHING **
! modifies    ** NOTHING **
! uses value  /MAT/    SS       WCR      WCS
! local vars  AREA     B1       B2       B3       C1       C2       C3
!             L        LOOP     M        N        N1       N2       N3
!             WC1      WC2      WC3      XMUL
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      REAL*8 area , b1 , b2 , b3 ,
     &     c1 , c2 , c3 ,    P  
      REAL*8  SE ,  Store , Tn ,  wc1 , wc2 , wc3 ,
     &      X , xmul , Y
      INTEGER Kfltyp , l , loop , m , n , n1 , n2 , n3 , Nelem ,
     &        Nnode , Nodmat  
C*** End of declarations inserted by SPAG
      
      
      DIMENSION Nodmat(Nelem,9) , P(Nnode) , Tn(Nnode) , X(Nnode) ,
     &          Y(Nnode)
	
      Store = 0.0
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
        loop = 1
        IF ( Nodmat(n,3)/=Nodmat(n,4) .AND. Nodmat(n,4)/=0 ) loop = 2
C---    rectangular element is the sum of two triangular elements
        DO l = 1 , loop
          n1 = Nodmat(n,1)
          n2 = Nodmat(n,l + 1)
          n3 = Nodmat(n,l + 2)
C--       compute element matrices for triangular element
          c1 = X(n3) - X(n2)
          c2 = X(n1) - X(n3)
          c3 = X(n2) - X(n1)
          b1 = Y(n2) - Y(n3)
          b2 = Y(n3) - Y(n1)
          b3 = Y(n1) - Y(n2)
          xmul = 1.
C--       for axisymmetric flow multiply by the radius
          IF ( Kfltyp==1 ) xmul = (X(n1) + X(n2) + X(n3))/3.
          area = 0.5*xmul*(c3*b2 - c2*b3)
          IF ( P(n1)*P(n2)*P(n3)<0.0 ) THEN
            Tn(n1) = WCR(m) + (WCS(m) - WCR(m))*SE(P(n1),m)
            Tn(n2) = WCR(m) + (WCS(m) - WCR(m))*SE(P(n2),m)
            Tn(n3) = WCR(m) + (WCS(m) - WCR(m))*SE(P(n3),m)
            wc1 = Tn(n1)
            wc2 = Tn(n2)
            wc3 = Tn(n3)
          ELSE   ! saturated flow
            wc1 = SS(m)*P(n1)
            wc2 = SS(m)*P(n2)
            wc3 = SS(m)*P(n3)
          ENDIF
c         STORE=STORE+AREA*(TN(N1)+TN(N2)+TN(N3))/3.
          Store = Store + area*(wc1 + wc2 + wc3)/3.
        ENDDO
      ENDDO
      END SUBROUTINE MASS
 
!*==specify.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
C***********************************************************************
C-- this subroutine puts in the specified value of unknowns
C***********************************************************************
      SUBROUTINE SPECIFY(A,B,Its,Kode,Mband,Nd,Nnode,Nt,P1)
      IMPLICIT NONE
!*--********************************************************************
!A OUTPUT - A
!A OUTPUT - B
!A INPUT  - ITS
!A INPUT  - KODE
!A INPUT  - MBAND
!A INPUT  - ND
!A INPUT  - NNODE
!A INPUT  - NT
!A INPUT  - P1
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   CONCNT   MAINSB
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  I        N
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      INTEGER i , Its , Kode , Mband , n , Nd , Nnode , Nt
      REAL*8 P1
C*** End of declarations inserted by SPAG
 
      REAL*8 A , B
 
 
      DIMENSION A(Nnode,Mband) , B(Nnode) , Kode(Nnode) , Nd(Nnode) ,
     &          Nt(Nnode) , P1(Nnode)
 
      DO n = 1 , Nnode
        IF ( Kode(n)>=1 ) THEN
	! Boundary nodes condition. 1=Dirichlet condition (prescribed head), 
      !                           0=prescribed flux. 
          DO i = 1 , Nt(n)
				! Solve X from AX=B.
            A(n,i) = 0.		! If using Newton-Raphson scheme, 
                              ! because of constant head boundary, gradient X = 0.
          ENDDO
							! If using Picard scheme, 
          A(n,Nd(n)) = 1.D10
			                ! because of constant head boundary, 
                              ! solution head X = P1 (head of previous iteration).
          B(n) = 0.

          IF ( Its==1 ) B(n) = P1(n)*1.D10
        ENDIF
      ENDDO
      END SUBROUTINE SPECIFY
!*==se.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
	SUBROUTINE SPECIFY_O(A,B,Its,Kode,Mband,Nd,Nnode,Nt,P1)
      IMPLICIT NONE

      INTEGER i , Its , Kode , Mband , n , Nd , Nnode , Nt
      REAL*8 P1
C*** End of declarations inserted by SPAG
 
      REAL*8 A , B
 
 
      DIMENSION A(Nnode,Mband) , B(Nnode) , Kode(Nnode) , Nd(Nnode) ,
     &          Nt(Nnode) , P1(Nnode)
 
      DO n = 1 , Nnode
        IF ( Kode(n)>=1 ) THEN
          DO i = 1 , Nt(n)
            A(n,i) = 0.
          ENDDO
          A(n,Nd(n)) = 100000000 !1.
          B(n) = 0.
 !        IF ( Its==1 ) B(n) = P1(n)*1.D10
        ENDIF
      ENDDO
      END SUBROUTINE SPECIFY_O
 
 
C***********************************************************************
C-- FUNCTION TO EVALUATE DEGREE OF SATURATION
C***********************************************************************
      FUNCTION SE(H,M)
	USE material
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - H
!A INPUT  - M
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MASS     MATRIX   MOIST
! modifies    ** NOTHING **
! uses value  /MAT/    ALPHAT   BETAT    IDM
! local vars  EE
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      REAL*8 ee , H , SE 
      INTEGER  M , NSL
C*** End of declarations inserted by SPAG
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
      
      SE = 1.0
      IF ( H>=0.0 ) RETURN
      
      ! Van Genuchten-Mualem model
      IF ( IDM(M)==0 ) THEN
        SE = (1.0 + ABS(ALPHAT(M)*H)**BETAT(M))
     &       **(1.0/BETAT(M) - 1.0)
      
      ! Exponential model
      ELSEIF ( IDM(M)==1 ) THEN
        SE = EXP(ALPHAT(M)*H)
      
      ! Gardner-Russo model
      ELSEIF ( IDM(M)==2 ) THEN
        ee = 0.5*ALPHAT(M)*H
        !SE = EXP(ee)*(1.0 - ee)**(2.0/(BETAT(M) + 2.0))
        SE = (EXP(ee)*(1.0 - ee))**(2.0/(BETAT(M) + 2.0))   ! yu-li corrected 2015.10.29
      
      ! User specified model
      ELSEIF ( IDM(M)==3 ) THEN
C       SE=1.0/(1.0+.04*H*H)
c	      SE=1.0+.01*H
c       SE=ALPHAT(M)/(ALPHAT(M)+(-H)**BETAT(M))
c       formula developed for Hanford site
c       if(h.gt.-0.04) se=1.0
c	      if(h.le.-0.04)
c       se=0.1019*abs(h)**(-0.3489)/0.32
c	if    (se.gt.1) se=1
        SE = (1.0 + ABS(ALPHAT(M)*H)**BETAT(M))
     &       **( - (1.0 - 1.0/BETAT(M)))
      ENDIF
      END FUNCTION SE
!*==xcm.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- FUNCTION TO SPECIFY MOISTURE CAPACITY
C***********************************************************************
      FUNCTION XCM(H,M)
      use material
	IMPLICIT NONE
!*--********************************************************************
!A INPUT  - H
!A INPUT  - M
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MATRIX
! modifies    ** NOTHING **
! uses value  /MAT/    ALPHAT   BETAT    IDM      WCR      WCS
! local vars  DD       EE       GAMMA1   GAMMAT   S
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      REAL*8 dd ,  ee , gamma1 , gammat , H , 
     &     s 
      REAL*8 XCM
      INTEGER  M 
C*** End of declarations inserted by SPAG
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
      
      XCM = 0.0
      IF ( H>=0.0 ) RETURN
      
      ! Van Genuchten-Mualem model
      IF ( IDM(M)==0 ) THEN
        gammat = 1.0 - 1.0/BETAT(M)
        s = (1.0 + ABS(ALPHAT(M)*H)**BETAT(M))**( - gammat)
        gamma1 = 1.0/gammat
        XCM = ALPHAT(M)*(BETAT(M) - 1.0)*(WCS(M) - WCR(M))
     &        *s**gamma1*(1.0 - s**gamma1)**gammat
      
      ! Exponential model
      ELSEIF ( IDM(M)==1 ) THEN
        XCM = (WCS(M) - WCR(M))*ALPHAT(M)*EXP(ALPHAT(M)*H)
        
      ! Gardner-Russo model
      ELSEIF ( IDM(M)==2 ) THEN
        dd = 2.0/(BETAT(M) + 2.0)
        ee = 0.5*ALPHAT(M)*H
    !    XCM = 0.5*ALPHAT(M)*(WCS(M) - WCR(M))*EXP(ee)*(1.0 - ee)
    ! &        **dd*(1.0 - dd/(1.0 - ee))
        XCM = ALPHAT(M)**2*H*(EXP(ee)*(1.0 - ee))**dd   ! yu-li corrected 2015.10.29
     &        *(WCS(M) - WCR(M))/
     &        (BETAT(M) + 2.0)/(ALPHAT(M)*H - 2.0)
      
      ! User specified model
      ELSEIF ( IDM(M)==3 ) THEN
C       XCM=-.08*(WCS(M)-WCR(M))*H/(1+0.04*H*H)**2
c       XCM=.01*(WCS(M)-WCR(M))
c       XCM=ALPHAT(M)*BETAT(M)*WCS(M)*(-H)**(BETAT(M)-1)/
c       *          (ALPHAT(M)+(-H)**BETAT(M))**2
C       Hanford Simulation
c       if(h.gt.-0.04) xcm=0.001
c	      if(h.le.-0.04)
c       xcm=(0.3489)*0.1019*abs(h)**(-0.3489-1)
        gammat = 1.0 - 1.0/BETAT(M)
        s = (1.0 + ABS(ALPHAT(M)*H)**BETAT(M))**( - gammat)
        gamma1 = 1.0/gammat
        XCM = ALPHAT(M)*(BETAT(M) - 1.0)*(WCS(M) - WCR(M))
     &        *s**gamma1*(1.0 - s**gamma1)**gammat
      ENDIF
      END FUNCTION XCM
!*==xk.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- FUNCTION TO EVLAUTE UNSATURATED CONDUCTIVITY
C***********************************************************************
 
      FUNCTION XK(H,M,I)
	use material
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - H
!A INPUT  - M
!A INPUT  - I
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   INFLUX   MATRIX
! modifies    ** NOTHING **
! uses value  /MAT/    ALPHAK   ALPHAT   BETAK    BETAT    IDM
!             SATK     WCR      WCS
! local vars  GAMMA1   GAMMAK   RATIOX   S        SE       THETA
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      REAL*8  gamma1 , gammak , H , ratiox , s ,
     &     se 
      REAL*8 theta ,  XK
      INTEGER I ,  M 
C*** End of declarations inserted by SPAG
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
      
      XK = SATK(I,M)
      IF ( H>=0. ) RETURN
      
      ! Van Genuchten-Mualem model
      IF ( IDM(M)==0 ) THEN
        gammak = 1.0 - 1.0/BETAK(I,M)
        gamma1 = 1.0/gammak
        s = (1.0 + ABS(ALPHAK(I,M)*H)**BETAK(I,M))**( - gammak)
        XK = SATK(I,M)*SQRT(s)*(1.0 - (1.0 - s**(gamma1))**gammak)**2
      
      ! Exponential model
      ! Gardner-Russo model
      ELSEIF ( IDM(M)==1 .OR. IDM(M)==2 ) THEN
        XK = SATK(I,M)*EXP(ALPHAK(I,M)*H)
      
      ! User specified model
      ELSEIF ( IDM(M)==3 ) THEN
C       XK=SATK(I,M)/(1+.04*H*H)**4
c	      XK=SATK(I,M)*(1+.01*H)
C       XK=SATK(I,M)*ALPHAK(I,M)/(ALPHAK(I,M)+(-H)**BETAK(I,M))
 
c       Hanford simualtion
c
c       if(h.gt.-0.04) theta=0.32
c	      if(h.le.-0.04)
c       theta=0.1019*abs(h)**(-0.3489)
        se = (1.0 + ABS(ALPHAT(M)*H)**BETAT(M))
     &       **( - (1.0 - 1.0/BETAT(M)))
        theta = (WCS(M) - WCR(M))*se + WCR(M)
        XK = 0.002D0/42.45D0*DEXP(42.45D0*(theta - 0.0846))     !Kz(m/day)
        IF ( I==1 ) THEN
          ratiox = 988.48D0*theta*theta - 338.78D0*theta + 30.603D0
          XK = ratiox*XK
        ENDIF
c	      ratioy=693.11d0*theta*theta-237.55d0*theta+22.149d0
c	      xk=ratioy*xk
      ENDIF
      END FUNCTION XK
!******************************************************************************
!******************************************************************************
      subroutine sorttime(ctime,times,ntime,ntaltime)
      parameter(zero=1e-10)
      integer ntime,ntaltime
      real*8 ctime, times(ntaltime)
      logical found
      
      found=.true.
      !if(dabs(ctime)<zero) return  ! yu-li correct 2015.11.03
      if(ctime<zero) return         ! yu-li correct 2015.11.03
      do i=1,ntime
          !same value skip
          if(abs(times(i)-ctime)<zero) then
              found=.false.
              exit
          endif
          !need insert
          if(times(i)>ctime) then
              found=.false.
              !relocate time>ctime
              do k=ntime,i,-1
                  times(k+1)=times(k)
              enddo
              ntime=ntime+1
              times(i)=ctime
              exit
          endif
      enddo
      !not inserted, put at end
      if(found) then
          ntime=ntime+1
          times(ntime)=ctime
      endif
      
      return
      endsubroutine sorttime
!**********************************************************************************
!**********************************************************************************
      subroutine printout_FwdObs_for_inverse(nhead,kfltyp,ihead,count,
     &              Nodhead,obvtime,obvhead_pressure,obvhead_total,
     &              obvfx,obvfy,obvmoisture,
     &              obvconc,Nnode,observationame,kct,kprob)
      !================================================================================!
      ! Forward output into FwdObs.dat for inverse input files.                        !
      !================================================================================!
      IMPLICIT NONE
        
      real*8 y,obvtime,obvhead_pressure,obvhead_total,
     &                obvfx,obvfy,obvmoisture,obvconc
	Integer Nodhead,Nhead,Nnode,kprob
	Integer kfltyp,ihead,count,kct
	character*40 observationame
	dimension Nodhead(Nhead)
	dimension observationame(nhead)
      dimension obvtime(count)
      dimension obvhead_pressure(nhead,count),obvhead_total(nhead,count)
      dimension obvfx(nhead,count),obvfy(nhead,count)
      dimension obvmoisture(nhead,count),obvconc(nhead,count)
    	  
	Integer i,j


      ! "node #","time","pressure head","total head","moisture","flux","concentration","concentration flux"
      write(54,*) kct,nhead*count
      if(ihead==0) then
          if(kprob==1 .or. kprob==2) then
              do i=1,nhead
                  do j=1,count
                      write(54,'(I6,3XA10,7(1XE25.15))') Nodhead(i),
     & observationame(i),obvtime(j),obvhead_pressure(i,j),
     & obvfx(i,j),obvfy(i,j),obvmoisture(i,j),0.0,0.0 !obvconc(i,j)
                  enddo
              enddo
          elseif(kprob==3 .or. kprob==4) then
              do i=1,nhead
                  do j=1,count
                      write(54,'(I6,3XA10,7(1XE25.15))') Nodhead(i),
     & observationame(i),obvtime(j),obvhead_pressure(i,j),
     & obvfx(i,j),obvfy(i,j),obvmoisture(i,j),obvconc(i,j),0.0 !obvconc(i,j)
                  enddo
              enddo
          endif
      elseif(ihead==1) then
          if(kprob==1 .or. kprob==2) then
              do i=1,nhead
                  do j=1,count
                      write(54,'(I6,3XA10,7(1XE25.15))') Nodhead(i),
     & observationame(i),obvtime(j),obvhead_total(i,j),
     & obvfx(i,j),obvfy(i,j),obvmoisture(i,j),0.0,0.0 !obvconc(i,j)
                  enddo
              enddo
          elseif(kprob==3 .or. kprob==4) then
              do i=1,nhead
                  do j=1,count
                      write(54,'(I6,3XA10,7(1XE25.15))') Nodhead(i),
     & observationame(i),obvtime(j),obvhead_total(i,j),
     & obvfx(i,j),obvfy(i,j),obvmoisture(i,j),obvconc(i,j),0.0 !obvconc(i,j)
                  enddo
              enddo
          endif
      endif
      
      ! file for cros correlation.dat start
      ! If is first time printout.
      if(kct==1) then
          open(999,file='file_for_cross_correlation.dat')
          write(999,'(A)',advance='no') ' -999 '
          write(999,'(10000000(3XE40.29))') (obvtime(j),j=1,count)
      else
          open(999,file='file_for_cross_correlation.dat',
     & ACCESS='APPEND')
      endif
      
      if(ihead==0) then
        do i=1,nhead
            write(999,'(I6,10000000(3XE40.29))') Nodhead(i),
     &          (obvhead_pressure(i,j),j=1,count)
        enddo
      elseif(kprob==3 .or. kprob==4) then
        do i=1,nhead
            write(999,'(I6,10000000(3XE40.29))') Nodhead(i),
     &          (obvhead_total(i,j),j=1,count),
     &          (obvconc(i,j),j=1,count)
        enddo
      else ! Flow only: obvconc is (1,1), so write heads alone.
        do i=1,nhead
            write(999,'(I6,10000000(3XE40.29))') Nodhead(i),
     &          (obvhead_total(i,j),j=1,count)
        enddo
      endif
      
      close(999)
      ! file for cross correlation.dat end

      return
      !================================================================================!
	! End of printout FwdObs.dat for inverse                                          !
	!================================================================================!    
      end subroutine printout_FwdObs_for_inverse   


      subroutine seepageface_bc(q_seepage_bc,ichecknow_seepage,Nnode,
     &                          kode,p,Q)
      !================================================================================!
	! Seepage face boundary condition                                                !
	!================================================================================! 
	implicit none
	  
	integer ichecknow_seepage,Nnode,kode(Nnode)
      real*8 q_seepage_bc(Nnode),p(Nnode),Q(Nnode)
      
      integer i
	
	
	DO i=1,Nnode
          if(kode(i).eq.-2) then
              if(p(i).ge.0) then
                  kode(i)=2
                  p(i)=0
                  ichecknow_seepage = 1
              endif
          elseif(kode(i).eq.2) then
              if(Q(i).ge.0) then         ! if flux get into the domain.
                  kode(i)=-2
                  Q(i)=q_seepage_bc(i)
                  ichecknow_seepage = 1
              endif
          endif
      ENDDO
      
      return
      !================================================================================!
	! End of seepage face boundary condition                                         !
	!================================================================================!
      end subroutine seepageface_bc 
      
      
      subroutine read_validation_data(kprob,nnode,nelem,nhead,
     & timkod,Nodhead,ihead,kfltyp,y,validation_h,kestimate,
     & sestimate,iter_max_vali,Ks_validation,Ss_validation,
     &              validation_iter)
          IMPLICIT NONE
      !================================================================================!
      !
      !================================================================================!
      ! validation_control.dat format
      ! 
      ! validationFlag  0=no validation; otherwise= run validation forward only.
      ! Ks_validation 1=use estimated K field at each iteration to run forward; otherwise= use K field in material.dat.
      ! Ss_validation 1=use estimated Ss field at each iteration to run forward; otherwise= use Ss field in material.dat.
      ! iter_max_vali integer, maximum sets (iteration) of estimated property fields would be read.
      ! 
      ! Example
      ! 1
      ! 1
      ! 1
      ! 84
      ! 
      ! validation_h.dat format
      ! measurement head at node #1 at output time y1
      ! measurement head at node #1 at output time y2
      ! ...
      ! ...
      ! measurement head at node #2 at output time y1
      ! measurement head at node #2 at output time y2
      ! ...
      ! ...
      ! 
      ! node number should be the same order as that in obwell.dat.
      !     
          integer kprob,nnode,nelem,nhead,Nodhead(nhead),
     &                      ihead,kfltyp
          real*8 y(nnode),timkod
          integer timkod_1,tmp
          
          integer i,j,validation_iter
          integer Ks_validation,Ss_validation
          integer iter_max_vali,first_time_read
          real*8 validation_h(nhead*-1*timkod,3)
          real*8 kestimate(nelem,iter_max_vali)
          real*8 sestimate(nelem,iter_max_vali)

          
          timkod_1 = timkod
          ! Read validation head
          open(91,file="validation_h.dat")
          
          do i=1,nhead*-1*timkod
              tmp=mod(i,-1*timkod_1)
              if(tmp==0) tmp=-1*timkod_1
              j = Nodhead((i-tmp)/(-1*timkod_1)+1)
              validation_h(i,1)=j
              if(kprob<=2) then
                  read(91,*) validation_h(i,2)
              else
                  read(91,*) validation_h(i,2),validation_h(i,3)
              endif
              
              ! Change from total head to pressure head.
              if(kfltyp>0) then
                  j=validation_h(i,1)
                  validation_h(i,2) = validation_h(i,2) - ihead*y(j)
	        endif
          enddo
          close(91)

          ! Read validation K field
          if (Ks_validation == 1) then
          first_time_read = 1

          open(91,file="O-kestimate.dat")
          read(91,'(A1)') 
          read(91,'(A1)')

          do j=1,iter_max_vali
              read(91,'(21XI4)') validation_iter ! Will dependent on format in subroutine writeres().
              
              if (first_time_read == 1) then
                do i=1,2*nnode
                  read(91,'(A1)')
                enddo
              endif
              do i=1,2*nelem
                read(91,'(A1)')
              enddo
              do i=1,nelem
                read(91,*) kestimate(i,j)
              enddo
              if (first_time_read == 1) then
                  do i=1,nelem
                    read(91,'(A1)')
                  enddo
                  first_time_read = 0
              endif
          enddo
          close(91)
          endif

          ! Read validation Ss field
          if (Ss_validation == 1) then
          first_time_read = 1

          open(91,file="O-sestimate.dat")
          read(91,'(A1)') 
          read(91,'(A1)')
      
          do j=1,iter_max_vali
              read(91,'(A1)')
              
              if (first_time_read == 1) then
                do i=1,2*(nnode+nelem)
                  read(91,'(A1)')
                enddo
              endif
              do i=1,nelem
                read(91,*) sestimate(i,j)
              enddo
              if (first_time_read == 1) then
                  do i=1,nelem
                    read(91,'(A1)')
                  enddo
                  first_time_read = 0
              endif
          enddo
          close(91)
          endif
          
          return
      !================================================================================!
      !
      !================================================================================!    
      end subroutine read_validation_data
      
      
      
      subroutine Check_Unreasonalbe_Value(pms,nnode,nmat,printmessage,
     & fflag,sflag,aflag,nflag,tsflag,trflag,nts_inv,nfor,nctimes)
      USE material
	IMPLICIT NONE
	EXTERNAL :: printmessage
      
      integer nnode,nmat,nts_inv,nfor,nctimes
      real*8 pms(nnode,nts_inv,nctimes)
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      integer i,j,k
      CHARACTER*128 string
      
      integer negativeFlag
      
      negativeFlag=0
      do k=1,nctimes
      do j=1,nfor
        do i=1,nnode
          if(pms(i,j,k)<=0) then
              WRITE (string,*) 'Simulated head is <=0 ',
     *                         'at node', i, 'at stress', k
              !CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
              negativeFlag=1
          elseif(pms(i,j,k)/=pms(i,j,k)) then
              WRITE (string,*) 'Simulated head is NAN ',
     *                         'at node', i, 'at stress', k
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(pms(i,j,k)>10**13) then
              WRITE (string,*) 'Simulated head is infinite ',
     *                         'at node', i, 'at stress', k
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      enddo
      enddo
      if(negativeFlag==1) WRITE (string,*) 'Simulated head is <=0 ',
     *                         'Please check O-printmessage.dat'
      
      !!! Can rep;ace bad values using previous estimation!!! yu-li
      if(fflag==1) then
        do i=1,nmat
          if(SATK_MatGrid(1,i)>10**13) then
              WRITE (string,*) 'Estimated K is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(SATK_MatGrid(1,i)/=SATK_MatGrid(1,i)) then
              WRITE (string,*) 'Estimated K is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      endif
      if(sflag==1) then
        do i=1,nmat
          if(SS_MatGrid(i)>10**13) then
              WRITE (string,*) 'Estimated Ss is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(SS_MatGrid(i)/=SS_MatGrid(i)) then
              WRITE (string,*) 'Estimated Ss is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      endif
      if(aflag==1) then
        do i=1,nmat
          if(ALPHAK_MatGrid(1,i)>10**13) then
              WRITE (string,*) 'Estimated alpha is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(ALPHAK_MatGrid(1,i)/=ALPHAK_MatGrid(1,i)) then
              WRITE (string,*) 'Estimated alpha is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      endif
      if(nflag==1) then
        do i=1,nmat
          if(idm_MatGrid(i)/=1) then
            if(BETAK_MatGrid(1,i)>10**13) then
              WRITE (string,*) 'Estimated beta is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
            elseif(BETAK_MatGrid(1,i)/=BETAK_MatGrid(1,i)) then
              WRITE (string,*) 'Estimated beta is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
            endif
          else
            if(ALPHAT_MatGrid(i)>10**13) then
              WRITE (string,*) 'Estimated beta is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
            elseif(ALPHAT_MatGrid(i)/=ALPHAT_MatGrid(i)) then
              WRITE (string,*) 'Estimated beta is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
            endif
          endif
        enddo
      endif
      if(tsflag==1) then
        do i=1,nmat
          if(WCS_MatGrid(i)>10**13) then
              WRITE (string,*) 'Estimated ts is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(WCS_MatGrid(i)/=WCS_MatGrid(i)) then
              WRITE (string,*) 'Estimated ts is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      endif
      if(trflag==1) then
        do i=1,nmat
          if(WCR_MatGrid(i)>10**13) then
              WRITE (string,*) 'Estimated tr is infinite ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          elseif(WCR_MatGrid(i)/=WCR_MatGrid(i)) then
              WRITE (string,*) 'Estimated tr is NAN ',
     *                         'at material element', i
              CALL PRINTMESSAGE(string)
              call PrintMessage_5(trim(adjustl(string)))
          endif
        enddo
      endif
      
      
      return
      endsubroutine Check_Unreasonalbe_Value
      
      
      subroutine criteria2(fflag,tol1)
      implicit none
          
      integer fflag
      real*8 tol1
          
      if(fflag==1) then
          if(tol1>10**13) then ! Infinite
              tol1=999
          elseif(tol1/=tol1) then ! NAN
              tol1=999
          endif
      endif
      
      return
      endsubroutine criteria2
      
      ! Backup for chisq < ohisq condition.
      ! Backup if converge.
      subroutine BackupConverge(ohisq,chisq,pvar,evar,pvars,evars,
     & pvara,evara,pvarn,evarn,pvarts,evarts,pvartr,evartr,
     & pvarp,evarp,psad,bigdif,
     & backhdatait,hdatait,maxnhwdata,
     & nmat,isize,fflag,oldEstf,Estf,oldRffr,Rffr,
     & sflag,oldests,ests,oldRssr,Rssr,
     & aflag,oldesta,esta,oldRaar,Raar,
     & nflag,oldestn,estn,oldRnnr,Rnnr,
     & tsflag,oldestts,estts,oldRtstsr,Rtstsr,
     & trflag,oldesttr,esttr,oldRtrtrr,Rtrtrr,
     & pflag,pflag2,pflag3,oldestp,estp,oldRppr,Rppr_node,nnode_pump,
     & ntpump,Rppr_size)
      implicit none
      
      real*8 ohisq(5),chisq(5),pvar,evar,pvars,evars,
     & pvara,evara,pvarn,evarn,pvarts,evarts,pvartr,evartr,
     & pvarp,evarp,psad,bigdif
      
      integer maxnhwdata
      real*8 backhdatait(maxnhwdata),hdatait(maxnhwdata)
      
      integer*8 isize
      integer nmat,fflag,sflag,aflag,nflag,tsflag,trflag
      real*8 oldEstf(nmat),Estf(nmat),oldRffr(isize),Rffr(isize),
     & oldests(nmat),ests(nmat),oldRssr(isize),Rssr(isize),
     & oldesta(nmat),esta(nmat),oldRaar(isize),Raar(isize),
     & oldestn(nmat),estn(nmat),oldRnnr(isize),Rnnr(isize),
     & oldestts(nmat),estts(nmat),oldRtstsr(isize),Rtstsr(isize),
     & oldesttr(nmat),esttr(nmat),oldRtrtrr(isize),Rtrtrr(isize)
      
      integer pflag,pflag2,pflag3,nnode_pump,ntpump
      integer*8 Rppr_size
      real*8 oldestp(nnode_pump*ntpump),estp(nnode_pump*ntpump),
     & oldRppr(Rppr_size),Rppr_node(Rppr_size)
      
      integer i
      
      
	ohisq(:)=chisq(:)
	pvar=evar
	pvars=evars
	pvara=evara
	pvarn=evarn
	pvarts=evarts
	pvartr=evartr
      pvarp=evarp
	psad=bigdif
	do i=1,maxnhwdata
          backhdatait(i)=hdatait(i)
      enddo
      ! Rubin start
      if(fflag==1) then
          do i=1, nmat 
             oldEstf(i) = Estf(i)
          enddo
          do i=1,isize
             oldRffr(i) = Rffr(i) 
          enddo
      endif
      if(sflag==1) then
          do i=1, nmat
             oldests(i) = ests(i)
          enddo
          do i=1,isize
             oldRssr(i) = Rssr(i) 
          enddo
      endif
      if(aflag==1) then
          do i=1, nmat
             oldesta(i) = esta(i)
          enddo
          do i=1,isize
             oldRaar(i) = Raar(i) 
          enddo
      endif
      if(nflag==1) then
          do i=1, nmat
             oldestn(i) = estn(i)
          enddo
          do i=1,isize
             oldRnnr(i) = Rnnr(i) 
          enddo
      endif
      if(tsflag==1) then
          do i=1, nmat
             oldestts(i) = estts(i)
          enddo
          do i=1,isize
             oldRtstsr(i) = Rtstsr(i) 
          enddo
      endif
      if(trflag==1) then
          do i=1, nmat
             oldesttr(i) = esttr(i)
          enddo
          do i=1,isize
             oldRtrtrr(i) = Rtrtrr(i) 
          enddo
      endif
      ! Rubin end
      if(pflag==1 .or. pflag2==1 .or. pflag3==1) then
          do i=1,nnode_pump*ntpump
             oldestp(i) = estp(i)
          enddo
          do i=1,Rppr_size
             oldRppr(i) = Rppr_node(i) 
          enddo
          !previous_node_to_be_est_pump(:)=node_to_be_est_pump(:)
      endif

      return
      endsubroutine BackupConverge
     
      
      ! Backup for chisq < ohisq condition.
      ! Backup if converge.
      subroutine BackupConverge_fft(ohisq,chisq,pvar,evar,pvars,evars,
     & pvara,evara,pvarn,evarn,pvarts,evarts,pvartr,evartr,
     & pvarp,evarp,pvarBCH,evarBCH,psad,bigdif,
     & backhdatait,hdatait,maxnhwdata,
     & hflag,oldEsth,esth,oldRhhr,Rhhr,
     & nmat,isize,ncompfft,
     & fflag,oldEstf,Estf,oldRffr,Rffr,oldRffr_fft,Rffr_fft,
     & sflag,oldests,ests,oldRssr,Rssr,oldRssr_fft,Rssr_fft,
     & aflag,oldesta,esta,oldRaar,Raar,oldRaar_fft,Raar_fft,
     & nflag,oldestn,estn,oldRnnr,Rnnr,oldRnnr_fft,Rnnr_fft,
     & tsflag,oldestts,estts,oldRtstsr,Rtstsr,oldRtstsr_fft,Rtstsr_fft,
     & trflag,oldesttr,esttr,oldRtrtrr,Rtrtrr,oldRtrtrr_fft,Rtrtrr_fft,
     & pflag,pflag2,pflag3,oldestp,estp,oldRppr,Rppr_node,nnode_pump,
     & ntpump,Rppr_size,
     & bchflag,oldestBCH,estBCH,oldRoor,Roor_node,nnode_BCH,
     & ntBCH,Roor_size)
      implicit none
      
      real*8 ohisq,chisq,pvar,evar,pvars,evars,
     & pvara,evara,pvarn,evarn,pvarts,evarts,pvartr,evartr,
     & pvarp,evarp,pvarBCH,evarBCH,psad,bigdif
      
      integer maxnhwdata
      real*8 backhdatait(maxnhwdata),hdatait(maxnhwdata)
      
      integer*8 isize
      integer nmat,fflag,sflag,aflag,nflag,tsflag,trflag
      real*8 oldEstf(nmat),Estf(nmat),
     & oldests(nmat),ests(nmat),
     & oldesta(nmat),esta(nmat),
     & oldestn(nmat),estn(nmat),
     & oldestts(nmat),estts(nmat),
     & oldesttr(nmat),esttr(nmat)
      real*8 oldRffr(isize),Rffr(isize),
     & oldRssr(isize),Rssr(isize),
     & oldRaar(isize),Raar(isize),
     & oldRnnr(isize),Rnnr(isize),
     & oldRtstsr(isize),Rtstsr(isize),
     & oldRtrtrr(isize),Rtrtrr(isize)
      integer ncompfft
      real*8 oldRffr_fft(ncompfft,3,nmat),Rffr_fft(ncompfft,3,nmat),
     & oldRssr_fft(ncompfft,3,nmat),Rssr_fft(ncompfft,3,nmat),
     & oldRaar_fft(ncompfft,3,nmat),Raar_fft(ncompfft,3,nmat),
     & oldRnnr_fft(ncompfft,3,nmat),Rnnr_fft(ncompfft,3,nmat),
     & oldRtstsr_fft(ncompfft,3,nmat),Rtstsr_fft(ncompfft,3,nmat),
     & oldRtrtrr_fft(ncompfft,3,nmat),Rtrtrr_fft(ncompfft,3,nmat)
      
      integer pflag,pflag2,pflag3,nnode_pump,ntpump
      integer*8 Rppr_size
      real*8 oldestp(nnode_pump*ntpump),estp(nnode_pump*ntpump),
     & oldRppr(Rppr_size),Rppr_node(Rppr_size)
      
      integer bchflag,nnode_BCH,ntBCH
      integer*8 Roor_size
      real*8 oldestBCH(nnode_BCH*ntBCH),estBCH(nnode_BCH*ntBCH),
     & oldRoor(Roor_size),Roor_node(Roor_size)
      
      integer hflag
      real*8 oldRhhr(maxnhwdata,maxnhwdata),Rhhr(maxnhwdata,maxnhwdata),
     & oldEsth(maxnhwdata),Esth(maxnhwdata)
      
      integer i
      
      
	ohisq=chisq
	pvar=evar
	pvars=evars
	pvara=evara
	pvarn=evarn
	pvarts=evarts
	pvartr=evartr
      pvarp=evarp
      pvarBCH=evarBCH
	psad=bigdif
      backhdatait(:)=hdatait(:)
      
      if(hflag==1) then
          oldEsth(:) = Esth(:)
          oldRhhr(:,:)=Rhhr(:,:)
      endif
      
      if(fflag==1) then
          oldEstf(:) = Estf(:)
          !oldRffr(:) = Rffr(:) 
          !oldRffr_fft(:,:,:) = Rffr_fft(:,:,:) 
      endif
      if(sflag==1) then
          oldests(:) = ests(:)
          !oldRssr(:) = Rssr(:)
          !oldRssr_fft(:,:,:) = Rssr_fft(:,:,:)
      endif
      if(aflag==1) then
          oldesta(:) = esta(:)
          !oldRaar(:) = Raar(:)
          !oldRaar_fft(:,:,:) = Raar_fft(:,:,:)
      endif
      if(nflag==1) then
          oldestn(:) = estn(:)
          !oldRnnr(:) = Rnnr(:)
          !oldRnnr_fft(:,:,:) = Rnnr_fft(:,:,:)
      endif
      if(tsflag==1) then
          oldestts(:) = estts(:)
          !oldRtstsr(:) = Rtstsr(:)
          !oldRtstsr_fft(:,:,:) = Rtstsr_fft(:,:,:)
      endif
      if(trflag==1) then
          oldesttr(:) = esttr(:)
          !oldRtrtrr(:) = Rtrtrr(:)
          !oldRtrtrr_fft(:,:,:) = Rtrtrr_fft(:,:,:)
      endif
      if(pflag==1 .or. pflag2==1 .or. pflag3==1) then
          do i=1,nnode_pump*ntpump
             oldestp(i) = estp(i)
          enddo
          !do i=1,Rppr_size
          !   oldRppr(i) = Rppr_node(i) 
          !enddo
          !previous_node_to_be_est_pump(:)=node_to_be_est_pump(:)
      endif
      if(bchflag==1) then
          do i=1,nnode_BCH*ntBCH
             oldestBCH(i) = estBCH(i)
          enddo
          !do i=1,Roor_size
          !   oldRoor(i) = Roor_node(i) 
          !enddo
          !previous_node_to_be_est_BCH(:)=node_to_be_est_BCH(:)
      endif

      return
      endsubroutine BackupConverge_fft
      
      
      subroutine root_zzy(x,y,h,nnode,Gr,time,timep,Iconv,
     & Qtot,Qin,Qout,Dt,nodmat,nelem)
      implicit none
      
      integer nnode,Iconv,Nodmat(Nelem,9),nelem
      real*8 x(nnode),y(nnode),h(nnode),Q(nnode),time,timep,
     & Qtot,Qin,Qout,Dt
      
      integer i,nx,ny
      real*8 dx,dy,tmp,sum,area
      
      real*8 h50,hv,hv50,p1,p2,alpha(nnode)
      real*8 x0,y0,Xm,Ym,x1,y1,px,py,b1(nnode)
      real*8 rootindex(nnode),b(nnode)
      real*8 Sp(nnode),Tp,Tcp,Tcp1,St
      real*8 Ta
      
      real*8 qmult,Gr(nnode)
      
      
      alpha(:)=0
      rootindex(:)=0
      b(:)=0
      b1(:)=0
      Sp(:)=0
      Q(:)=0
      
      ! eq 4 stress function
      h50=-800 ! empirical parameter
      hv=1 ! empirical parameter
      hv50=1 ! empirical parameter
      p1=3 ! empirical parameter
      p2=-999999 ! empirical parameter
      do i=1,nnode
          alpha(i)=(1+(h(i)/h50)**p1)
          alpha(i)=1/alpha(i)
      enddo
      
      
      ! eq 11 root distribution function
      x0=15 ! original point of tree base
      y0=15 ! original point of tree base
      Xm= 10 ! Max length of root
      Ym= 10 ! Max length of root
      ! Determine whether the node is root or not.
      do i=1,nnode
          if(abs(x(i)-x0)<=Xm .and. abs(y(i)-y0)<=Ym) then
              rootindex(i)=1 ! Index of whether the node is root or not.
          else
              rootindex(i)=0 ! Index of whether the node is root or not.
          endif
      enddo
      
      x1=1 ! x star, empirical parameter
      y1=1 ! y star, empirical parameter
      do i=1,nnode
          dx=x1-x(i)+x0
          px=1 ! empirical parameter
          !if(dx<0) then
          !    px=1 ! empirical parameter
          !else
          !    ! px=???
          !endif
          dy=y1-y(i)+y0
          py=1 ! empirical parameter
          !if(dy<0) then
          !    py=1 ! empirical parameter
          !else
          !    ! py=???
          !endif
          tmp=-(px/Xm*abs(dx)+py/Ym*abs(dy))
          tmp=exp(tmp)
          b1(i)=(1-(x(i)-x0)/Xm)*(1-(y(i)-y0)/Ym)*tmp
      enddo
      
      ! eq 6 normalized water uptake distribution
      ! Check number of element at x and y directions.
      do i=1,nelem
          if(i/=nodmat(i,1)) then
              nx=i-1      ! Number of element at x direction.
              ny=nelem/nx ! Number of element at y direction.
              exit
          endif
      enddo
      
      sum=0
      do i=1,nnode
          if(rootindex(i)==1) then
              ! Check node position
              if(i==1) then
                  ! Lower Left coner
                  dx=(x(i+1)-x(i))/2
                  dy=(y(i+nx+1)-y(i))/2
              elseif(i==nx+1) then
                  ! Lower Right coner
                  dx=(x(i)-x(i-1))/2
                  dy=(y(i+nx+1)-y(i))/2
              elseif(i==(1+(nx+1)*ny)) then
                  ! Upper Left coner
                  dx=(x(i+1)-x(i))/2
                  dy=(y(i)-y(i-nx-1))/2
              elseif(i==nnode) then
                  ! Upper Right coner
                  dx=(x(i)-x(i-1))/2
                  dy=(y(i)-y(i-nx-1))/2
              elseif(i>1 .and. i<(nx+1)) then
                  ! Lower Boundary
                  dx=(x(i+1)-x(i-1))/2
                  dy=(y(i+nx+1)-y(i))/2
              elseif(mod(i,(nx+1))==0) then
                  ! Right Boundary
                  dx=(x(i)-x(i-1))/2
                  dy=(y(i+nx+1)-y(i-nx-1))/2
              elseif(mod(i,(nx+1))==1) then
                  ! Left Boundary
                  dx=(x(i+1)-x(i))/2
                  dy=(y(i+nx+1)-y(i-nx-1))/2
              elseif(i>(nnode-nx) .and. i<=nnode) then
                  ! Upper Boundary
                  dx=(x(i+1)-x(i-1))/2
                  dy=(y(i)-y(i-nx-1))/2
              else
                  ! Inside node
                  dx=(x(i+1)-x(i-1))/2
                  dy=(y(i+nx+1)-y(i-nx-1))/2
              endif
              area=dx*dy
              sum=sum+b1(i)*area
          endif
      enddo
      do i=1,nnode
          b(i)=b1(i)/sum
      enddo
      
      ! eq 5 spatial variation of the potential extraction
      Tcp=75*(1-exp(-time/66)**2) ! Cumulative potential transpiration rate
      Tcp1 = 75*(1-exp(-timep/66)**2)
      Tp = -(Tcp-Tcp1)
!      Tp = 1
      !Tcp: cm
      !time: day
!      Tp= -2 ! potential transpiration rate
      St=10
      do i=1,nnode
          Sp(i)=b(i)*Tp*St
      enddo
      
      ! eq 3 root uptake
      do i=1,nnode
          if(rootindex(i)==1) Q(i)=alpha(i)*Sp(i)
      enddo
      
      ! eq 10 actual transpiration rate
      sum=0
      do i=1,nnode
          if(rootindex(i)==1) sum=sum+Q(i)
      enddo
      Ta=sum/St
      
      
      ! Update B matrix
      qmult =144
      do i=1,nnode
          Gr(i) = Gr(i) + Q(i)*qmult
      enddo
      
      ! Mass Balance Calculation
      IF ( Iconv==1 ) THEN
        DO i = 1 , Nnode
          Qtot = Qtot + Q(i)*Dt
          IF ( Q(i)>0.0 ) THEN
            Qin = Qin + Q(i)*Dt
          ELSE
            Qout = Qout + Q(i)*Dt
          ENDIF
        ENDDO
      ENDIF

      return
      endsubroutine root_zzy

      subroutine Peclet(nnode,nelem,nodmat,Q1,Q2,x,y,time)
      use material
      implicit none
      
      integer nnode,nelem,Nodmat(Nelem,9)
      real*8 x(nnode),y(nnode),Q1(nnode),Q2(nnode),time
      
      ! Peclet number
      real*8 dx,dy,tmp_K,tmp_Ss,Peclet_x,Peclet_y,
     & Q1e(nelem),Q2e(nelem),sum
      
      integer nus,i,j
      
      !open(889,file='O-Peclet Number.dat',ACCESS='APPEND')
      ! Calculate flux at element center
      nus=4
      do i=1,nelem
          sum=0
          do j=1,nus
              sum=sum+Q1(nodmat(i,j))
          enddo
          Q1e(i)=sum/nus
          sum=0
          do j=1,nus
              sum=sum+Q2(nodmat(i,j))
          enddo
          Q2e(i)=sum/nus
      enddo
      
      do i=1,nelem
          dx=(x(nodmat(i,2))-x(nodmat(i,1)))/2
          dy=(y(nodmat(i,4))-y(nodmat(i,1)))/2
              
          tmp_K=satk(1,i)
          tmp_Ss=ss(i)
          Peclet_x=abs((Q1(i)*dx)/(tmp_K/tmp_Ss))
          
          tmp_K=satk(2,i)
          tmp_Ss=ss(i)
          Peclet_y=abs((Q2(i)*dy)/(tmp_K/tmp_Ss))
              
          if(Peclet_x>2 .or. Peclet_y>2)
     & write(889,'(f15.8,1xi6,2(1xf15.8))') time,i,Peclet_x,Peclet_y
      enddo
          
      !close(889)
          
      return
      endsubroutine Peclet
      
      subroutine entrop(nnode,nmat,x,y,nodmatmat,Rffr,
     & isize,Rhh,maxnhwdata)
      implicit none
      
      integer nnode,nmat,NodMatMat(nmat,9),maxnhwdata
      integer*8 isize
      real*8 x(nnode),y(nnode),Rffr(isize),Rhh(maxnhwdata,maxnhwdata)
      
      integer i
      real*8 entropyf,entropyh,pentropy,sum,tarea,area,w1,w2,std,H
      
      ! Assuming lnK is normal distribution
      !pentropy=entropy
      sum=0
      tarea=0
      do i=1,nmat
          ! Size of each element
          w1 = X(nodmatmat(i,2)) - X(nodmatmat(i,1))
          w2 = Y(nodmatmat(i,4)) - Y(nodmatmat(i,1))
          area=w1*w2
          ! Domain size
          tarea=tarea+area
          
          std=(Rffr(i*(i+1)/2))**0.5
          !H=0.5+0.5*log(2*3.14159265)+log(std)
          H=log(std)
              
          ! Use area to weight the entropy
          H=H*area
          sum=sum+H
      enddo
      entropyf=sum/tarea
      
      sum=0
      do i=1,maxnhwdata
          std=(Rhh(i,i))**0.5
          !H=0.5+0.5*log(2*3.14159265)+log(std)
          H=log(std)
          sum=sum+H
      enddo
      entropyh=sum
      write(7756,*) entropyf,entropyh
          
      return
      endsubroutine entrop