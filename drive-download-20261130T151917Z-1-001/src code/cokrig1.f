* COKRIG1
* This is the first cokriged estimate of the parameters, f,a,n.
* If iter.ne.1, (ie. do not iterate) then the program writes
* out the cokriged parameter perturbation fields and stops.
* If iter.eq.1, (ie. do iterate) then a cokriged estimate of 
* perturbations in the log transformed f,a, and n parameters 
* is returned.  In addition, the residual parameter covariance 
* arrays are computed and returned.
      subroutine cokrig1(x,y,nodmat,nelem,
     c nnode,ferr,iout,iter,porw,nsolver,hdata,hdatait,herr,
     c maxnhwdata,printmessage,nmat,Rhh,
     & hflag,Rhhr,Rhhr_dia,esth,
     c MatCenter,NNodeMat,NodMatMat,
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
     c cxp,cyp,varp,modelp,npdata,lpdata,pdata,pdata_In_pumpt,
     C estp,p_node,initp,ntpump,pumpt,ctp,pumptCenter,
     & nnode_pump,node_to_be_est_pump,
     & bchflag,Roor_node,Roor_size,Roh_node,
     & cxBCH,cyBCH,varBCH,modelBCH,nBCHdata,lBCHdata,BCHdata,
     & BCHdata_In_BCHt,estBCH,BCH_node,initBCH,ntBCH,BCHt,
     & ctBCH,BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & nprocs,myrank)
      
      use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      integer nprocs,myrank
      
	INTEGER MAXND,maxnhwdata,ITER,NSOLVER,IOUT
      parameter(maxnd=20000)
      character*2 porw(maxnhwdata)
      integer nelem,nnode
      
      integer Nodmat(Nelem,9)
      real*8 bigdif,tmp,herr
      
      real*8 x(nnode),y(nnode)
      
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	
	real*8 Rhh(maxnhwdata,maxnhwdata)
	integer nmat
	real*8 MatCenter(Nmat,4)
      integer NNodeMat,NodMatMat(nmat,9)
      integer MatGridNum
      
      ! Estimate pumping yuli 2016.05.17
      integer pflag,modelp,npphw,nnode_pump,
     & node_to_be_est_pump(nnode_pump)
      real*8 estp(nnode_pump*ntpump)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      real*8 cxp,cyp,varp
      integer npdata,lpdata(maxnd),pdata_In_pumpt(maxnd)
      real*8 pdata(maxnd,2)
      real*8 perr
      real*8 p_node(nnode*ntpump),initp(nnode*ntpump)
      real*8 tmp_NodeCenter(nnode,3)
      integer ntpump
      real*8 pumpt(maxnd),ctp,pumptCenter(maxnd)
      ! Estimate pumping yuli 2016.05.17
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,modelBCH,nBCHphw,nnode_BCH,
     & node_to_be_est_BCH(nnode_BCH)
      real*8 estBCH(nnode_BCH*ntBCH)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size)
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      real*8 cxBCH,cyBCH,varBCH
      integer nBCHdata,lBCHdata(maxnd),BCHdata_In_BCHt(maxnd)
      real*8 BCHdata(maxnd,2)
      real*8 BCHerr
      real*8 BCH_node(nnode*ntBCH),initBCH(nnode*ntBCH)
      !real*8 tmp_NodeCenter(nnode,3)
      integer ntBCH
      real*8 BCHt(maxnd),ctBCH,BCHtCenter(maxnd)
      ! Estimate boundary head yuli 2017.10.16
      
      integer i,n,k,kk,kkk,StaFlag
      real*8 bigdif_zone(5),tmp_zone(5)
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      ! Stablizer
      real*8 ferr,serr,aerr,nerr,tserr,trerr
      
      ! Hard data
      integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
      real*8 fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),
     & vndata(maxnd,2),tsdata(maxnd,2),trdata(maxnd,2)
      integer lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd)
      
      ! Initial field
      real*8 initk(nmat),initss(nmat),inita(nmat),initn(nmat),
     & initts(nmat),inittr(nmat)
      
      ! Cov model
      real*8 cx,cy,var,cxs,cys,vars,cxa,cya,vara,cxn,cyn,varn,
     & cxts,cyts,varts,cxtr,cytr,vartr
      integer model,models,modela,modeln,modelts,modeltr
      
      integer nfphw,nsphw,naphw,nnphw,ntsphw,ntrphw !nfphw=nfdata+nhwdatansphw
      
      real*8 Estf(nmat),ests(nmat),Esta(nmat),
     & estn(nmat),Estts(nmat),esttr(nmat)
      
      integer*8 isize
      real*8 Rffr(isize),Rssr(isize),Raar(isize),Rnnr(isize),
     & Rtstsr(isize),Rtrtrr(isize)
      
      ! Rffr fft compression
      integer fftFlag,ncompfft
      real*8 Rffr_fft(ncompfft,3,nmat),Rssr_fft(ncompfft,3,nmat),
     & Raar_fft(ncompfft,3,nmat),Rnnr_fft(ncompfft,3,nmat),
     & Rtstsr_fft(ncompfft,3,nmat),Rtrtrr_fft(ncompfft,3,nmat)
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     & Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     & Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      
      real*8 tmp_SATK2(nmat,2) ! Material element.
      !real*8 tmp_SATK2(nelem,2) ! Computational element.
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 Rhhr(maxnhwdata,maxnhwdata),Rhhr_dia(maxnhwdata),
     & esth(maxnhwdata)
      
      CHARACTER*64 filefout,filesout,filesample
      
      filefout = 'O-cokrigk.dat'
      filesout = 'O-cokrigs.dat'
      filesample = ''
       
        
        !Add stabilizer on the diagonal term
        bigdif_zone(:)=0 ! Max. head variance (head uncertainty).
        do i=1,maxnhwdata
          if(porw(i)=='p') then
      if(Rhh(i,i).gt.bigdif_zone(1)) bigdif_zone(1)=Rhh(i,i)
          elseif(porw(i)=='q1') then
      if(Rhh(i,i).gt.bigdif_zone(2)) bigdif_zone(2)=Rhh(i,i)
          elseif(porw(i)=='q2') then
      if(Rhh(i,i).gt.bigdif_zone(3)) bigdif_zone(3)=Rhh(i,i)
          elseif(porw(i)=='q') then
      if(Rhh(i,i).gt.bigdif_zone(4)) bigdif_zone(4)=Rhh(i,i)
          elseif(porw(i)=='w') then
      if(Rhh(i,i).gt.bigdif_zone(5)) bigdif_zone(5)=Rhh(i,i)
          endif
        enddo
        do i=1,5
          tmp_zone(i)=herr*bigdif_zone(i)
        enddo
        do i=1,maxnhwdata
          if(porw(i)=='p') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(1) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(1) ! levenberg marquardt algorithm
          elseif(porw(i)=='q1') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(2) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(2) ! levenberg marquardt algorithm
          elseif(porw(i)=='q2') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(3) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(3) ! levenberg marquardt algorithm
          elseif(porw(i)=='q') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(4) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(4) ! levenberg marquardt algorithm
          elseif(porw(i)=='w') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(5) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(5) ! levenberg marquardt algorithm
          endif
        enddo
      ! Rubin end
      
      ! Update h ! yu-li 2018.12.01
      if(hflag==1) Rhh(:,:)=Rhh(:,:)+Rhhr(:,:)
      
    !  ! Update h ! yu-li 2018.12.01
    !  if(hflag==1) 
    ! & call fourDVar(Rhh,hdata,hdatait,maxnhwdata,Rhhr,
    ! & Rhhr_dia,esth,
    ! & nprocs,myrank)
      
      nfphw=nfdata+maxnhwdata
      nsphw=nsdata+maxnhwdata
      naphw=nadata+maxnhwdata
      nnphw=nndata+maxnhwdata
      ntsphw=ntsdata+maxnhwdata
      ntrphw=ntrdata+maxnhwdata
      npphw=npdata+maxnhwdata
      nBCHphw=nBCHdata+maxnhwdata
      serr=ferr
      aerr=ferr
      nerr=ferr
      tserr=ferr
      trerr=ferr
      perr=ferr
      BCHerr=ferr
* COKRIG f*******************************************************
	! Rubin start
      if(fflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,iter,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
        ! bugs in cokrig1_zone2...... yuli 2018.03.15 need to be corrected
    !    call cokrig1_zone2(nfdata,Rfh,Rhh,x,y,hdatait,initk,
    ! *   fdata,hdata,nmat,nfphw,porw,
    ! *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
    ! *   printmessage,nodmat,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,iter,
     *   nnode,nsolver,Estf,
     *   ncompfft,Rffr_fft,Rffr_dia,lfdata,ferr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif

         ! Update K
         do n=1,nmat
            !satk_MatGrid(1,n) = exp(Estf(n)+log(SATK_MatGrid(1,n)))
            !satk_MatGrid(2,n) = exp(Estf(n)+log(SATK_MatGrid(2,n)))
            !satk_MatGrid(3,n) = exp(Estf(n)+log(SATK_MatGrid(3,n)))
            satk_MatGrid(:,n) = exp(Estf(n)+log(SATK_MatGrid(:,n)))
            
         enddo
         do n=1,nelem
            MatGridNum = nodmat(n,9) ! 3-D
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
            !satk(1,n)=satk_MatGrid(1,MatGridNum)
            !satk(2,n)=satk_MatGrid(2,MatGridNum)
            !satk(3,n)=satk_MatGrid(3,MatGridNum)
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
            write(61,'(A)') 
     &'Variables="x","y","Pert. ln(K)","Var. ln(K)","K"'
      
            ! Material element.
            tmp_SATK2 = transpose(satk_MatGrid(:,:)) ! To avoid warning message.
            call writeres_zone2(x,y,nodmat,nelem,nnode,
     & nmat,NNodeMat,NodMatMat,1,0,61,0,
     & tmp_SATK2(:,1),Rffr_dia)
         
            ! Computational element.
    !        tmp_SATK2 = transpose(SATK(:,:)) ! To avoid warning message.
    !        call writeres_zone4(x,y,nodmat,nelem,nnode,
    ! & nelem,NodMatMat,1,0,61,0,
    ! & tmp_SATK2(:,1),Rffr_dia)
            close(61)
          endif
	endif
	
* COKRIG S*******************************************************
	if(sflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(nsdata,Rsh,Rhh,x,y,hdatait,initss,
     *   sdata,hdata,nmat,nsphw,porw,models,vars,cxs,cys,iter,
     *   nnode,nsolver,ests,Rssr,isize,Rssr_dia,lsdata,serr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(nsdata,Rsh,Rhh,x,y,hdatait,initss,
     *   sdata,hdata,nmat,nsphw,porw,models,vars,cxs,cys,iter,
     *   nnode,nsolver,ests,
     *   ncompfft,Rssr_fft,Rssr_dia,lsdata,serr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif
         
         ! Update Ss
         ! Rubin start
         do n=1,nmat
              ss_MatGrid(n) = exp(ests(n)+log(SS_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              ss(n)=ss_MatGrid(MatGridNum)
         enddo
         ! Rubin end 
         if(myrank==0) then
    !       call writeres_zone(x,y,nodmat,Estf,
    ! *nelem,nnode,1,isize,Rffr,Rssr,
    ! *sflag,0,ests,filefout,filesout,filesample,
    ! *hdata,hdata,maxnhwdata,0,0,
    ! *.false.,0,nmat,NNodeMat,NodMatMat,0)
          
           open(61,file='O-krigs.dat')
           write(61,'(A)') 'title="  "'           
           write(61,'(A)') 
     &'Variables="x","y","Pert. ln(Ss)","Var. ln(Ss)","Ss"'
      
          ! Material element.
          call writeres_zone2(x,y,nodmat,nelem,nnode,
     & nmat,NNodeMat,NodMatMat,1,0,61,0,
     & SS_MatGrid,Rssr_dia)
         
          ! Computational element.
    !      call writeres_zone4(x,y,nodmat,nelem,nnode,
    ! & nelem,NodMatMat,1,0,61,0,
    ! & Ss,Rffr_dia)
          close(61)
         endif
      endif
      ! Rubin end
* COKRIG a*******************************************************
	if(aflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(nadata,Rah,Rhh,x,y,hdatait,inita,
     *   adata,hdata,nmat,naphw,porw,modela,vara,cxa,cya,iter,
     *   nnode,nsolver,Esta,Raar,isize,Raar_dia,ladata,aerr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(nadata,Rah,Rhh,x,y,hdatait,inita,
     *   adata,hdata,nmat,naphw,porw,modela,vara,cxa,cya,iter,
     *   nnode,nsolver,Esta,
     *   ncompfft,Raar_fft,Raar_dia,ladata,aerr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif
         
         ! Update a
         do n=1,nmat
      ALPHAK_MatGrid(1,n) = exp(Esta(n)+log(ALPHAK_MatGrid(1,n)))
      ALPHAK_MatGrid(2,n) = exp(Esta(n)+log(ALPHAK_MatGrid(2,n)))
      if(idm_matgrid(n)/=1) 
     & ALPHAT_MatGrid(n) = exp(Esta(n)+log(ALPHAT_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              ALPHAK(1,n)=ALPHAK_MatGrid(1,MatGridNum)
              ALPHAK(2,n)=ALPHAK_MatGrid(2,MatGridNum)
              if(idm(n)/=1) ALPHAT(n)=ALPHAT_MatGrid(MatGridNum)
         enddo
         
      endif
* COKRIG n*******************************************************
	if(nflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(nndata,Rnh,Rhh,x,y,hdatait,initn,
     *   vndata,hdata,nmat,nnphw,porw,modeln,varn,cxn,cyn,iter,
     *   nnode,nsolver,estn,Rnnr,isize,Rnnr_dia,lndata,nerr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(nndata,Rnh,Rhh,x,y,hdatait,initn,
     *   vndata,hdata,nmat,nnphw,porw,modeln,varn,cxn,cyn,iter,
     *   nnode,nsolver,estn,
     *   ncompfft,Rnnr_fft,Rnnr_dia,lndata,nerr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif
         
         ! Update n
         do n=1,nmat
      BETAK_MatGrid(1,n) = exp(estn(n)+log(BETAK_MatGrid(1,n)))
      BETAK_MatGrid(2,n) = exp(estn(n)+log(BETAK_MatGrid(2,n)))
           BETAT_MatGrid(n) = exp(estn(n)+log(BETAT_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              BETAK(1,n)=BETAK_MatGrid(1,MatGridNum)
              BETAK(2,n)=BETAK_MatGrid(2,MatGridNum)
              BETAT(n)=BETAT_MatGrid(MatGridNum)
         enddo
         
         ! If exp model
         do n=1,nmat
      if(idm_matgrid(n)==1) 
     & ALPHAT_MatGrid(n) = exp(estn(n)+log(ALPHAT_MatGrid(n)))
         enddo
         do n=1, nelem
           MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
           if(idm(n)==1) ALPHAT(n)=ALPHAT_MatGrid(MatGridNum)
         enddo
         
         
      endif
* COKRIG ts*******************************************************
	if(tsflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(ntsdata,Rtsh,Rhh,x,y,hdatait,initts,
     * tsdata,hdata,nmat,ntsphw,porw,modelts,varts,cxts,cyts,iter,
     * nnode,nsolver,Estts,Rtstsr,isize,Rtstsr_dia,ltsdata,tserr,
     * maxnhwdata,printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(ntsdata,Rtsh,Rhh,x,y,hdatait,initts,
     * tsdata,hdata,nmat,ntsphw,porw,modelts,varts,cxts,cyts,iter,
     *   nnode,nsolver,Estts,
     *   ncompfft,Rtstsr_fft,Rtstsr_dia,ltsdata,tserr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif
         
         ! Update a
         do n=1,nmat
           WCS_MatGrid(n) = exp(Estts(n)+log(WCS_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              WCS(n)=WCS_MatGrid(MatGridNum)
         enddo
         
      endif
* COKRIG tr*******************************************************
	if(trflag==1) then
            if(fftFlag/=1) then
        call cokrig1_zone3(ntrdata,Rtrh,Rhh,x,y,hdatait,inittr,
     * trdata,hdata,nmat,ntrphw,porw,modeltr,vartr,cxtr,cytr,iter,
     *  nnode,nsolver,esttr,Rtrtrr,isize,Rtrtrr_dia,ltrdata,trerr,
     * maxnhwdata,printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            else
        call cokrig1_zone_fft(ntrdata,Rtrh,Rhh,x,y,hdatait,inittr,
     * trdata,hdata,nmat,ntrphw,porw,modeltr,vartr,cxtr,cytr,iter,
     *   nnode,nsolver,esttr,
     *   ncompfft,Rtrtrr_fft,Rtrtrr_dia,ltrdata,trerr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
            endif
         
         ! Update a
         do n=1,nmat
           WCR_MatGrid(n) = exp(esttr(n)+log(WCR_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              WCR(n)=WCR_MatGrid(MatGridNum)
         enddo
         
      endif
* COKRIG p*******************************************************
      if(pflag==1) then
        tmp_NodeCenter(:,1)=0
        tmp_NodeCenter(:,2)=x(:)
        tmp_NodeCenter(:,3)=y(:)
        
        ! Use perturbation when doing cokriging.
          do i=1,npdata
        pdata(i,2)=
     &  pdata(i,2)-initp((pdata_In_pumpt(i)-1)*nnode+pdata(i,1))
          enddo
          
        call cokrig1_zone_pump(npdata,maxnhwdata,Rph_node,Rhh,x,y,
     *   pdata,hdata,nnode_pump,npphw,porw,modelp,varp,cxp,cyp,x,y,iter,
     *   nnode,nsolver,estp,Rppr_node,lpdata,perr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,tmp_NodeCenter,nelem,ntpump,
     *   pumpt,ctp,pumptCenter,pdata_In_pumpt,
     *   nnode,node_to_be_est_pump,initp,hdatait)
         ! Harddata
         !do n=1,npdata
         !   estp((pdata_In_pumpt(n)-1)*nnode+nint(pdata(n,1)))=0
         !enddo
        
         ! Update pumping
         do n=1,nnode*ntpump
            p_node(n) = initp(n)
         enddo
         do i=1,ntpump
           do n=1,nnode_pump
            k=(i-1)*nnode+node_to_be_est_pump(n)
            kk=(i-1)*nnode_pump+n
            p_node(k) = estp(kk) + initp(k)
           enddo
         enddo
         
         ! Use perturbation when doing cokriging.
      do i=1,npdata
        pdata(i,2)=
     &  pdata(i,2)+initp((pdata_In_pumpt(i)-1)*nnode+pdata(i,1))
      enddo
         
         ! Printout cokrig result
         if(myrank==0) then
         open(unit=61,file='O-cokrigp.dat')
         if(ntpump==1) then
             call writeres_node(0,nnode,nelem,NodMat,x,y,p_node,
     &Rppr_node,nnode_pump,node_to_be_est_pump,Rppr_size,61,0)
         else
             call writeres_node_3d(0,nnode,nelem,NodMat,x,y,p_node,
     &Rppr_node,Rppr_size,ntpump,pumpt,nnode_pump,node_to_be_est_pump,
     &61,0)
         endif
         close(61)
         endif
         
      endif
* COKRIG BCH*******************************************************
      if(bchflag==1) then
        tmp_NodeCenter(:,1)=0
        tmp_NodeCenter(:,2)=x(:)
        tmp_NodeCenter(:,3)=y(:)
        
        ! Use perturbation when doing cokriging.
          do i=1,nBCHdata
        BCHdata(i,2)=
     &  BCHdata(i,2)-
     &  initBCH((BCHdata_In_BCHt(i)-1)*nnode_BCH+BCHdata(i,1))
          enddo
          
        call cokrig1_zone_pump(nBCHdata,maxnhwdata,Roh_node,Rhh,x,y,
     *   BCHdata,hdata,nnode_BCH,nBCHphw,porw,modelBCH,varBCH,cxBCH,
     *   cyBCH,x,y,iter,
     *   nnode,nsolver,estBCH,Roor_node,lBCHdata,BCHerr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,tmp_NodeCenter,nelem,ntBCH,
     *   BCHt,ctBCH,BCHtCenter,BCHdata_In_BCHt,
     *   nnode,node_to_be_est_BCH,initBCH,hdatait)
         ! Harddata
         !do n=1,npdata
         !   estp((pdata_In_pumpt(n)-1)*nnode+nint(pdata(n,1)))=0
         !enddo
        
         ! Update pumping
         do n=1,nnode*ntBCH
            BCH_node(n) = initBCH(n)
         enddo
         do i=1,ntBCH
           do n=1,nnode_BCH
            k=(i-1)*nnode+node_to_be_est_BCH(n)
            kk=(i-1)*nnode_BCH+n
            BCH_node(k) = estBCH(kk) + initBCH(k)
           enddo
         enddo
         
         ! Use perturbation when doing cokriging.
      do i=1,nBCHdata
        BCHdata(i,2)=
     &  BCHdata(i,2)+initBCH((BCHdata_In_BCHt(i)-1)*nnode+BCHdata(i,1))
      enddo
         
         ! Printout cokrig result
         if(myrank==0) then
         open(unit=61,file='O-cokrigBCH.dat')
         if(ntBCH==1) then
             call writeres_node(0,nnode,nelem,NodMat,x,y,BCH_node,
     &Roor_node,nnode_BCH,node_to_be_est_BCH,Roor_size,61,0)
         else
             call writeres_node_3d(0,nnode,nelem,NodMat,x,y,BCH_node,
     &Roor_node,Roor_size,ntBCH,BCHt,nnode_BCH,
     &node_to_be_est_BCH,61,0)
         endif
         close(61)
         endif
         
      endif
      
	
      return
      end
      subroutine cokrig1_3D(x,y,z,nodmat,nelem,
     c nnode,ferr,iout,iter,porw,nsolver,hdata,hdatait,herr,
     c maxnhwdata,printmessage,nmat,Rhh,
     & hflag,Rhhr,Rhhr_dia,esth,
     c MatCenter,NNodeMat,NodMatMat,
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
      
      use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      integer nprocs,myrank
      
	INTEGER MAXND,maxnhwdata,ITER,NSOLVER,IOUT
      parameter(maxnd=20000)
      character*2 porw(maxnhwdata)
      integer nelem,nnode
      
      integer Nodmat(Nelem,9)
      real*8 bigdif,tmp,herr
      
      real*8 x(nnode),y(nnode),z(nnode)
      
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	
	real*8 Rhh(maxnhwdata,maxnhwdata)
	integer nmat
	real*8 MatCenter(Nmat,4)
      integer NNodeMat,NodMatMat(nmat,9)
      integer MatGridNum
      
      integer i,n,k,kk,kkk,StaFlag
      real*8 bigdif_zone(5),tmp_zone(5)
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      ! Stablizer
      real*8 ferr,serr,aerr,nerr,tserr,trerr
      
      ! Hard data
      integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
      real*8 fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),
     & vndata(maxnd,2),tsdata(maxnd,2),trdata(maxnd,2)
      integer lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd)
      
      ! Initial field
      real*8 initk(nmat),initss(nmat),inita(nmat),initn(nmat),
     & initts(nmat),inittr(nmat)
      
      ! Cov model
      real*8 cx,cy,cz,var,cxs,cys,czs,vars,cxa,cya,cza,vara,
     & cxn,cyn,czn,varn,cxts,cyts,czts,varts,cxtr,cytr,cztr,vartr
      integer model,models,modela,modeln,modelts,modeltr
      
      integer nfphw,nsphw,naphw,nnphw,ntsphw,ntrphw !nfphw=nfdata+nhwdatansphw
      
      real*8 Estf(nmat),ests(nmat),Esta(nmat),
     & estn(nmat),Estts(nmat),esttr(nmat)
      
      integer*8 isize
      real*8 Rffr(isize),Rssr(isize),Raar(isize),Rnnr(isize),
     & Rtstsr(isize),Rtrtrr(isize)
      
      ! Rffr fft compression
      integer fftFlag,ncompfft
      real*8 Rffr_fft(ncompfft,3,nmat),Rssr_fft(ncompfft,3,nmat),
     & Raar_fft(ncompfft,3,nmat),Rnnr_fft(ncompfft,3,nmat),
     & Rtstsr_fft(ncompfft,3,nmat),Rtrtrr_fft(ncompfft,3,nmat)
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata),
     & Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata),
     & Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      
      real*8 tmp_SATK2(nmat,2) ! Material element.
      !real*8 tmp_SATK2(nelem,2) ! Computational element.
      
      ! Update h ! yu-li 2018.12.01
      integer hflag
      real*8 Rhhr(maxnhwdata,maxnhwdata),Rhhr_dia(maxnhwdata),
     & esth(maxnhwdata)
      
      CHARACTER*64 filefout,filesout,filesample
      
      filefout = 'O-cokrigk.dat'
      filesout = 'O-cokrigs.dat'
      filesample = ''
       
        
        !Add stabilizer on the diagonal term
        bigdif_zone(:)=0 ! Max. head variance (head uncertainty).
        do i=1,maxnhwdata
          if(porw(i)=='p') then
      if(Rhh(i,i).gt.bigdif_zone(1)) bigdif_zone(1)=Rhh(i,i)
          elseif(porw(i)=='q1') then
      if(Rhh(i,i).gt.bigdif_zone(2)) bigdif_zone(2)=Rhh(i,i)
          elseif(porw(i)=='q2') then
      if(Rhh(i,i).gt.bigdif_zone(3)) bigdif_zone(3)=Rhh(i,i)
          elseif(porw(i)=='q') then
      if(Rhh(i,i).gt.bigdif_zone(4)) bigdif_zone(4)=Rhh(i,i)
          elseif(porw(i)=='w') then
      if(Rhh(i,i).gt.bigdif_zone(5)) bigdif_zone(5)=Rhh(i,i)
          endif
        enddo
        do i=1,5
          tmp_zone(i)=herr*bigdif_zone(i)
        enddo
        do i=1,maxnhwdata
          if(porw(i)=='p') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(1) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(1) ! levenberg marquardt algorithm
          elseif(porw(i)=='q1') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(2) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(2) ! levenberg marquardt algorithm
          elseif(porw(i)=='q2') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(3) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(3) ! levenberg marquardt algorithm
          elseif(porw(i)=='q') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(4) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(4) ! levenberg marquardt algorithm
          elseif(porw(i)=='w') then
              !Rhh(i,i)=Rhh(i,i)*(1+herr) ! If obs data dimensions (units) or orders of magnitude are different.
              !Rhh(i,i)=Rhh(i,i)+tmp_zone(5) ! If obs data dimensions (units) or orders of magnitude are identical.
              Rhh(i,i)=Rhh(i,i)*(1+herr)+tmp_zone(5) ! levenberg marquardt algorithm
          endif
        enddo
      ! Rubin end
      
      ! Update h ! yu-li 2018.12.01
      if(hflag==1) Rhh(:,:)=Rhh(:,:)+Rhhr(:,:)
      
    !  ! Update h ! yu-li 2018.12.01
    !  if(hflag==1) 
    ! & call fourDVar(Rhh,hdata,hdatait,maxnhwdata,Rhhr,
    ! & Rhhr_dia,esth,
    ! & nprocs,myrank)
      
      nfphw=nfdata+maxnhwdata
      nsphw=nsdata+maxnhwdata
      naphw=nadata+maxnhwdata
      nnphw=nndata+maxnhwdata
      ntsphw=ntsdata+maxnhwdata
      ntrphw=ntrdata+maxnhwdata
      !npphw=npdata+maxnhwdata
      !nBCHphw=nBCHdata+maxnhwdata
      serr=ferr
      aerr=ferr
      nerr=ferr
      tserr=ferr
      trerr=ferr
      !perr=ferr
      !BCHerr=ferr
* COKRIG f*******************************************************
	! Rubin start
      if(fflag==1) then
        call cokrig1_zone3_3D(nfdata,Rfh,Rhh,x,y,z,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,cz,iter,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)

         ! Update K
         do n=1,nmat
            !satk_MatGrid(1,n) = exp(Estf(n)+log(SATK_MatGrid(1,n)))
            !satk_MatGrid(2,n) = exp(Estf(n)+log(SATK_MatGrid(2,n)))
            !satk_MatGrid(3,n) = exp(Estf(n)+log(SATK_MatGrid(3,n)))
            satk_MatGrid(:,n) = exp(Estf(n)+log(SATK_MatGrid(:,n)))
            
         enddo
         do n=1,nelem
            MatGridNum = nodmat(n,9) ! 3-D
      !if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
            !satk(1,n)=satk_MatGrid(1,MatGridNum)
            !satk(2,n)=satk_MatGrid(2,MatGridNum)
            !satk(3,n)=satk_MatGrid(3,MatGridNum)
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
            write(61,'(A)') 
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
            call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & nmat,nnode,NodMatMat,1,0,61,0,
     & tmp_SATK2(:,1),Rffr_dia)
            close(61)
          endif
	endif
	
* COKRIG S*******************************************************
	if(sflag==1) then
        call cokrig1_zone3_3D(nsdata,Rsh,Rhh,x,y,z,hdatait,initss,
     *   sdata,hdata,nmat,nsphw,porw,models,vars,cxs,cys,czs,iter,
     *   nnode,nsolver,ests,Rssr,isize,Rssr_dia,lsdata,serr,maxnhwdata, ! Yu-li corrected tmp to ferr 2016.03.03
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
         
         ! Update Ss
         do n=1,nmat
              ss_MatGrid(n) = exp(ests(n)+log(SS_MatGrid(n)))
         enddo
         do n=1, nelem
              MatGridNum = nodmat(n,9)
      !if(MatGridNum<=0 .or. MatGridNum>nelem) MatGridNum = nodmat(n,5) ! 2-D
              ss(n)=ss_MatGrid(MatGridNum)
         enddo
         
         if(myrank==0) then
    !       call writeres_zone(x,y,nodmat,Estf,
    ! *nelem,nnode,1,isize,Rffr,Rssr,
    ! *sflag,0,ests,filefout,filesout,filesample,
    ! *hdata,hdata,maxnhwdata,0,0,
    ! *.false.,0,nmat,NNodeMat,NodMatMat,0)
          
           open(61,file='O-krigs.dat')
           write(61,'(A)') 'title="  "'           
           write(61,'(A)') 
     &'Variables="x","y","Pert. ln(Ss)","Var. ln(Ss)","Ss"'
      
          ! Material element.
    !      call writeres_zone2(x,y,nodmat,nelem,nnode,
    ! & nmat,NNodeMat,NodMatMat,1,0,61,0,
    ! & SS_MatGrid,Rssr_dia)
         
          ! Computational element.
    !      call writeres_zone4(x,y,nodmat,nelem,nnode,
    ! & nelem,NodMatMat,1,0,61,0,
    ! & Ss,Rffr_dia)
            call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & nmat,nnode,NodMatMat,1,0,61,0,
     & SS_MatGrid,Rssr_dia)
          close(61)
         endif
      endif
      
	
      return
      end
!*****************************************************************************************
!*****************************************************************************************   
      ! Rubin added
      subroutine cokrig1_zone(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,iter,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
	USE material
      implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd
      parameter(maxnd=20000)
      
	integer maxnhwdata,nfphw,nus
      character*2 porw(maxnhwdata)
      
      integer nmat,nelem,nfdata,model,lfdata(Nmat)
	integer nsolver,iter
	integer MatGridNum,Nodmat(Nelem,9)
      integer i,j,n,nn,ka,kb
      
	real*8 covmod,est,sumff,tmpf,tmpp
	real*8 sumfh,x(nnode),y(nnode),tmp
      real*8 Rfh(nmat,maxnhwdata),
     c Rhh(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),wts(nfphw)
      real*8 cx,cy,var,xnc,ync,xnnc,ynnc
      real*8 Estf(nmat)
      real*8 fdata(maxnd,2),ferr,initk(nmat)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      integer*8 isize
	real*8 Rffr(isize),MatCenter(Nmat,4)
      real*8 Rffr_dia(nmat)
	integer nnode
      
      integer MethodFlag
      
      real*8 weights(nfphw,nmat)
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(nfphw,nfphw)
      
      ! QR decomposition
      real*8 c(nfphw),d(nfphw)
      
      
      !Rff
      do i=1,nfdata            !number of hard data
          ka=lfdata(i)
          xnc=MatCenter(ka,2)
          ync=MatCenter(ka,3)
          do j=i,nfdata
              kb=lfdata(j)
              xnnc=MatCenter(kb,2)
              ynnc=MatCenter(kb,3)
              a(i,j)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model) ! Can change to Rffr. yu-li
              a(j,i)=a(i,j)
          enddo
      enddo
      do i=1,nfdata            !number of hard data
         a(i,i)=a(i,i)+ferr
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
          MatGridNum = nodmat(nint(fdata(i,1)),5)
          do j=1,maxnhwdata
              a(i,j+nfdata)=Rfh(MatGridNum,j)  
              a(j+nfdata,i)=a(i,j+nfdata)
          enddo
      enddo
      
      !Rhh
      do j=1,maxnhwdata
         do i=1,maxnhwdata
            a(i+nfdata,j+nfdata)=Rhh(i,j)
         enddo
      enddo
      
      ! Error
      !do i=1,maxnhwdata
      !   a(i+nfdata,i+nfdata)=a(i+nfdata,i+nfdata)+0.001**2
      !enddo
            
!**********************************************************************************************
      MethodFlag=2
      ! Using LU decomposition
      if(myrank==0) call cpu_time(tmp)
      ! Rhh=LU
      if(nfphw<1000) then
          call CholeskyL(a,nfphw,L,MethodFlag)
          if(MethodFlag==3) call QRdecomp2(a,nfphw,c,d,
     & MethodFlag)
      ! Using Doolittle LU decomposition
      !call LUdecomp1(a,nfphw,L,U)
      !call LUdecomp1_1(a,nfphw,L,U,nprocs,myrank)
      else
      ! Using Cholesky LU decomposition
      !call CholeskyL_para2(a,nfphw,L,U,nprocs,myrank)
          call CholeskyL_para3(a,nfphw,L,nprocs,myrank,MethodFlag)
          if(MethodFlag==3) call QRdecomp(a,nfphw,c,d,
     & MethodFlag,nprocs,myrank)
      endif
      if(MethodFlag==4) then
          ! Rhh is singular
          if(myrank==0) write(*,*) 'Rhh is singular. Stop'
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          stop
      endif
      if(MethodFlag==3) then
          ! Constract R matrix
          L(:,:)=a(:,:)
          do i=1,nfphw
              L(i,i)=d(i)
          enddo
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) call cpu_time(est)
      if(myrank==0) write(*,*) 'LU Rhh',(est-tmp)/60,'min'
      
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
* estimation location cross-covariance vector at this element
          xnc=MatCenter(n,2)
          ync=MatCenter(n,3)
          do i=1,nfdata
              ka=lfdata(i)             !lfdata is element (block) number
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              b(i)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
          enddo
         
          do i=1,maxnhwdata
              b(i+nfdata)=Rfh(n,i)            
          enddo
          
          ! Solve krig weighting
          if(MethodFlag==2) then
              ! Using Cholesky LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(nfphw,L,a,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(a,nfphw,c,b)
              call LUdecomp3(nfphw,L,b,wts)
          endif
          
          est=0.
          do i=1,nfdata
              ! Convert hard data from normal scale to perturbation ln.
              tmpf=log(fdata(i,2))-log(initk(nint(fdata(i,1))))
              est=est+wts(i)*tmpf
          enddo
          ! Use perturbation when doing cokriging.
          ! Why we use perturbation when doing cokriging? yu-li
          do i=1,maxnhwdata
              est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))
          enddo  
          Estf(n)=est
          ! Store wts into a matrix to reduce the catche hit when calculating Rffr Yu-Li 2018.07.14
          weights(:,n)=wts(:)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,Estf,nmat)
      call SendInfo_r8_pms(nprocs,weights,nfphw,nmat,nmat)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
         
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
	call para_range_Rffr(nmat,isize,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
*------ Calculate residual Rffr covariance matrix
          ! Which one is faster? do i=1,nfdata or do nn=1,n in inner loop? Yu-Li 2018.07.14
          do i=1,nfdata
              ka=lfdata(i) 
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              
              do nn=1,n ! only from left to diagnoal terms are calculated
                  xnc=MatCenter(nn,2)
                  ync=MatCenter(nn,3)
                  
                  j=n*(n-1)/2+nn
    !              Rffr(j)=Rffr(j)-wts(i)*covmod(xnc,xnnc,ync,ynnc,
    ! c                cx,cy,var,model)
                  Rffr(j)=Rffr(j)-weights(i,n)*
     c covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
              enddo
          enddo
              
          do i=1,maxnhwdata
              sumfh=0.
              do nn=1,n ! only from left to diagnoal terms are calculated
                  j=n*(n-1)/2+nn
                  !Rffr(j)=Rffr(j)-wts(i+nfdata)*Rfh(nn,i)
                  Rffr(j)=Rffr(j)-weights(i+nfdata,n)*Rfh(nn,i)
              enddo
          enddo
          
          i=n*(n-1)/2+n
          if(Rffr(i).lt. 0.0) Rffr(i)=0.0
          Rffr_dia(n)=Rffr(i)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr) 
      !call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_estf(nprocs,Rffr_dia,nmat)
      call SendInfo_r8_Rffr2(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_Rffr_dia(nprocs,Rffr_dia,nmat,isize)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Bugs in SendInfo_r8_Rffr_dia, need to be fixed. yuli 2018.07.23
      do n=1,nmat
          i=n*(n-1)/2+n
          Rffr_dia(n)=Rffr(i)
      enddo
!**********************************************************************************************
  
      return
      endsubroutine cokrig1_zone
      
      subroutine cokrig1_zone3(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,iter,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
	USE material
      implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd
      parameter(maxnd=20000)
      
	integer maxnhwdata,nfphw,nus
      character*2 porw(maxnhwdata)
      
      integer nmat,nelem,nfdata,model,lfdata(Nmat)
	integer nsolver,iter
	integer MatGridNum,Nodmat(Nelem,9)
      integer i,j,k,m,n,nn,ka,kb
      
	real*8 covmod,est,sumff,tmpf,tmpp
	real*8 sumfh,x(nnode),y(nnode),tmp
      real*8 Rfh(nmat,maxnhwdata),
     c Rhh(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),wts(nfphw)
      real*8 cx,cy,var,xnc,ync,xnnc,ynnc
      real*8 Estf(nmat)
      real*8 fdata(maxnd,2),ferr,initk(nmat)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      integer*8 isize,kk,kk2
	real*8 Rffr(isize),MatCenter(Nmat,4)
      real*8 Rffr_dia(nmat)
	integer nnode
      
      integer MethodFlag
      
      real*8 weights(nfphw,nmat)
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(nfphw,nfphw)
      
      ! QR decomposition
      real*8 c(nfphw),d(nfphw)
      
      
      !Rff
      do i=1,nfdata            !number of hard data
          ka=lfdata(i)
          xnc=MatCenter(ka,2)
          ync=MatCenter(ka,3)
          do j=i,nfdata
              kb=lfdata(j)
              xnnc=MatCenter(kb,2)
              ynnc=MatCenter(kb,3)
              a(i,j)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model) ! Can change to Rffr. yu-li
              a(j,i)=a(i,j)
          enddo
      enddo
      do i=1,nfdata            !number of hard data
         a(i,i)=a(i,i)+ferr
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
          MatGridNum = nodmat(nint(fdata(i,1)),5)
          do j=1,maxnhwdata
              a(i,j+nfdata)=Rfh(MatGridNum,j)  
              a(j+nfdata,i)=a(i,j+nfdata)
          enddo
      enddo
      
      !Rhh
      do j=1,maxnhwdata
         do i=1,maxnhwdata
            a(i+nfdata,j+nfdata)=Rhh(i,j)
         enddo
      enddo
      
      ! Error
      !do i=1,maxnhwdata
      !   a(i+nfdata,i+nfdata)=a(i+nfdata,i+nfdata)+0.001**2
      !enddo
            
!**********************************************************************************************
      MethodFlag=2
      ! Using LU decomposition
      if(myrank==0) call cpu_time(tmp)
      ! Rhh=LU
      ! Using Doolittle LU decomposition
      !call LUdecomp1(a,nfphw,L,U)
      !call LUdecomp1_1(a,nfphw,L,U,nprocs,myrank)
      ! Using Cholesky LU decomposition
      !call CholeskyL_para2(a,nfphw,L,U,nprocs,myrank)
      call CholeskyL_para3(a,nfphw,L,nprocs,myrank,MethodFlag)
      if(MethodFlag==3) then
          ! Using QR decomposition
          call QRdecomp(a,nfphw,c,d,MethodFlag,nprocs,myrank)
          if(MethodFlag==4) then
              ! Rhh is singular
              if(myrank==0) write(*,*) 'Rhh is singular. Stop'
              CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
              stop
          endif
          ! Constract R matrix
          L(:,:)=a(:,:)
          do i=1,nfphw
              L(i,i)=d(i)
          enddo
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) call cpu_time(est)
      if(myrank==0) write(*,*) 'LU Rhh',(est-tmp)/60,'min'
      
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
* estimation location cross-covariance vector at this element
          xnc=MatCenter(n,2)
          ync=MatCenter(n,3)
          do i=1,nfdata
              ka=lfdata(i)             !lfdata is element (block) number
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              b(i)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
          enddo
         
          do i=1,maxnhwdata
              b(i+nfdata)=Rfh(n,i)            
          enddo
          
          ! Solve krig weighting
          if(MethodFlag==2) then
              ! Using Cholesky LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(nfphw,L,a,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(a,nfphw,c,b)
              call LUdecomp3(nfphw,L,b,wts)
          endif
          
          est=0.
          do i=1,nfdata
              ! Convert hard data from normal scale to perturbation ln.
              tmpf=log(fdata(i,2))-log(initk(nint(fdata(i,1))))
              est=est+wts(i)*tmpf
          enddo
          ! Use perturbation when doing cokriging.
          ! Why we use perturbation when doing cokriging? yu-li
          do i=1,maxnhwdata
              est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))
          enddo  
          Estf(n)=est
          ! Store wts into a matrix to reduce the catche hit when calculating Rffr Yu-Li 2018.07.14
          weights(:,n)=wts(:)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,Estf,nmat)
      call SendInfo_r8_pms(nprocs,weights,nfphw,nmat,nmat)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
         
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
	call para_range_Rffr(nmat,isize,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2
          
*------ Calculate residual Rffr covariance matrix
          ! Which one is faster? do i=1,nfdata or do nn=1,n in inner loop? Yu-Li 2018.07.14
          do i=1,nfdata
              ka=lfdata(i) 
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              
              do nn=1,n ! only from left to diagnoal terms are calculated
                  xnc=MatCenter(nn,2)
                  ync=MatCenter(nn,3)
                  
                  ! Avoid multipling error when the integer is too huge.
                  kk2=kk+nn
                  Rffr(kk2)=Rffr(kk2)-weights(i,n)*
     c covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
                  
!                  j=n*(n-1)/2+nn
    !              Rffr(j)=Rffr(j)-wts(i)*covmod(xnc,xnnc,ync,ynnc,
    ! c                cx,cy,var,model)
!                  Rffr(j)=Rffr(j)-weights(i,n)*
!     c covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
              enddo
          enddo
              
          do i=1,maxnhwdata
              sumfh=0.
              do nn=1,n ! only from left to diagnoal terms are calculated
                  
                  ! Avoid multipling error when the integer is too huge.
                  kk2=kk+nn
                  Rffr(kk2)=Rffr(kk2)-weights(i+nfdata,n)*Rfh(nn,i)
                  
                  !j=n*(n-1)/2+nn
                  !!Rffr(j)=Rffr(j)-wts(i+nfdata)*Rfh(nn,i)
                  !Rffr(j)=Rffr(j)-weights(i+nfdata,n)*Rfh(nn,i)
              enddo
          enddo
          
          ! Avoid multipling error when the integer is too huge.
          kk2=kk+n
          if(Rffr(kk2).lt. 0.0) Rffr(kk2)=0.0
          Rffr_dia(n)=Rffr(kk2)
          
          !i=n*(n-1)/2+n
          !if(Rffr(i).lt. 0.0) Rffr(i)=0.0
          !Rffr_dia(n)=Rffr(i)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr) 
      !call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_estf(nprocs,Rffr_dia,nmat)
      call SendInfo_r8_Rffr2(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_Rffr_dia(nprocs,Rffr_dia,nmat,isize)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Bugs in SendInfo_r8_Rffr_dia, need to be fixed. yuli 2018.07.23
      do n=1,nmat
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2+n
          Rffr_dia(n)=Rffr(kk)
          
          !i=n*(n-1)/2+n
          !Rffr_dia(n)=Rffr(i)
      enddo
!**********************************************************************************************
  
      return
      endsubroutine
      subroutine cokrig1_zone3_3D(nfdata,Rfh,Rhh,x,y,z,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,cz,iter,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
	USE material
      implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd
      parameter(maxnd=20000)
      
	integer maxnhwdata,nfphw,nus
      character*2 porw(maxnhwdata)
      
      integer nmat,nelem,nfdata,model,lfdata(Nmat)
	integer nsolver,iter
	integer MatGridNum,Nodmat(Nelem,9)
      integer i,j,k,m,n,nn,ka,kb
      
	real*8 covmod_3D,est,sumff,tmpf,tmpp
	real*8 sumfh,x(nnode),y(nnode),z(nnode),tmp
      real*8 Rfh(nmat,maxnhwdata),
     c Rhh(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),wts(nfphw)
      real*8 cx,cy,cz,var,xnc,ync,znc,xnnc,ynnc,znnc
      real*8 Estf(nmat)
      real*8 fdata(maxnd,2),ferr,initk(nmat)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      integer*8 isize,kk,kk2
	real*8 Rffr(isize),MatCenter(Nmat,4)
      real*8 Rffr_dia(nmat)
	integer nnode
      
      integer MethodFlag
      
      real*8 weights(nfphw,nmat)
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(nfphw,nfphw)
      
      ! QR decomposition
      real*8 c(nfphw),d(nfphw)
      
      
      !Rff
      do i=1,nfdata            !number of hard data
          ka=lfdata(i)
          xnc=MatCenter(ka,2)
          ync=MatCenter(ka,3)
          znc=MatCenter(ka,4)
          do j=i,nfdata
              kb=lfdata(j)
              xnnc=MatCenter(kb,2)
              ynnc=MatCenter(kb,3)
              znnc=MatCenter(kb,4)
              a(i,j)=covmod_3D(xnc,xnnc,ync,ynnc,znc,znnc,
     & cx,cy,cz,var,model) ! Can change to Rffr. yu-li
              a(j,i)=a(i,j)
          enddo
      enddo
      do i=1,nfdata            !number of hard data
         a(i,i)=a(i,i)+ferr
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
          MatGridNum = nodmat(nint(fdata(i,1)),9)
          do j=1,maxnhwdata
              a(i,j+nfdata)=Rfh(MatGridNum,j)  
              a(j+nfdata,i)=a(i,j+nfdata)
          enddo
      enddo
      
      !Rhh
      do j=1,maxnhwdata
         do i=1,maxnhwdata
            a(i+nfdata,j+nfdata)=Rhh(i,j)
         enddo
      enddo
      
      ! Error
      !do i=1,maxnhwdata
      !   a(i+nfdata,i+nfdata)=a(i+nfdata,i+nfdata)+0.001**2
      !enddo
            
!**********************************************************************************************
      MethodFlag=2
      ! Using LU decomposition
      if(myrank==0) call cpu_time(tmp)
      ! Rhh=LU
      ! Using Doolittle LU decomposition
      !call LUdecomp1(a,nfphw,L,U)
      !call LUdecomp1_1(a,nfphw,L,U,nprocs,myrank)
      ! Using Cholesky LU decomposition
      !call CholeskyL_para2(a,nfphw,L,U,nprocs,myrank)
      call CholeskyL_para3(a,nfphw,L,nprocs,myrank,MethodFlag)
      if(MethodFlag==3) then
          ! Using QR decomposition
          call QRdecomp(a,nfphw,c,d,MethodFlag,nprocs,myrank)
          if(MethodFlag==4) then
              ! Rhh is singular
              if(myrank==0) write(*,*) 'Rhh is singular. Stop'
              CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
              stop
          endif
          ! Constract R matrix
          L(:,:)=a(:,:)
          do i=1,nfphw
              L(i,i)=d(i)
          enddo
      endif
      
      CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      if(myrank==0) call cpu_time(est)
      if(myrank==0) write(*,*) 'LU Rhh',(est-tmp)/60,'min'
      
      call para_range(1,nmat,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
* estimation location cross-covariance vector at this element
          xnc=MatCenter(n,2)
          ync=MatCenter(n,3)
          znc=MatCenter(n,4)
          do i=1,nfdata
              ka=lfdata(i)             !lfdata is element (block) number
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              znnc=MatCenter(ka,4)
              b(i)=covmod_3D(xnc,xnnc,ync,ynnc,znc,znnc,
     & cx,cy,cz,var,model)
          enddo
         
          do i=1,maxnhwdata
              b(i+nfdata)=Rfh(n,i)            
          enddo
          
          ! Solve krig weighting
          if(MethodFlag==2) then
              ! Using Cholesky LU decomposition
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(nfphw,L,a,b,wts)
          elseif(MethodFlag==3) then
              ! Using QR decomposition
              ! Q'*Rfh=d
              ! R*wts=d
              call qrsolv(a,nfphw,c,b)
              call LUdecomp3(nfphw,L,b,wts)
          endif
          
          est=0.
          do i=1,nfdata
              ! Convert hard data from normal scale to perturbation ln.
              tmpf=log(fdata(i,2))-log(initk(nint(fdata(i,1))))
              est=est+wts(i)*tmpf
          enddo
          ! Use perturbation when doing cokriging.
          ! Why we use perturbation when doing cokriging? yu-li
          do i=1,maxnhwdata
              est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))
          enddo  
          Estf(n)=est
          ! Store wts into a matrix to reduce the catche hit when calculating Rffr Yu-Li 2018.07.14
          weights(:,n)=wts(:)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      call SendInfo_r8_estf(nprocs,Estf,nmat)
      call SendInfo_r8_pms(nprocs,weights,nfphw,nmat,nmat)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
         
      !call para_range(1,nmat,nprocs,myrank,istart,iend)
	call para_range_Rffr(nmat,isize,nprocs,myrank,istart,iend)
      do n=istart,iend
      !do n=1,nmat
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2
          
*------ Calculate residual Rffr covariance matrix
          ! Which one is faster? do i=1,nfdata or do nn=1,n in inner loop? Yu-Li 2018.07.14
          do i=1,nfdata
              ka=lfdata(i) 
              xnnc=MatCenter(ka,2)
              ynnc=MatCenter(ka,3)
              znnc=MatCenter(ka,4)
              
              do nn=1,n ! only from left to diagnoal terms are calculated
                  xnc=MatCenter(nn,2)
                  ync=MatCenter(nn,3)
                  znc=MatCenter(nn,4)
                  
                  ! Avoid multipling error when the integer is too huge.
                  kk2=kk+nn
                  Rffr(kk2)=Rffr(kk2)-weights(i,n)*
     c covmod_3D(xnc,xnnc,ync,ynnc,znc,znnc,cx,cy,cz,var,model)
                  
!                  j=n*(n-1)/2+nn
    !              Rffr(j)=Rffr(j)-wts(i)*covmod_3D(xnc,xnnc,ync,ynnc,
    ! c                znc,znnc,cx,cy,cz,var,model)
!                  Rffr(j)=Rffr(j)-weights(i,n)*
!     c covmod_3D(xnc,xnnc,ync,ynnc,znc,znnc,cx,cy,cz,var,model)
              enddo
          enddo
              
          do i=1,maxnhwdata
              sumfh=0.
              do nn=1,n ! only from left to diagnoal terms are calculated
                  
                  ! Avoid multipling error when the integer is too huge.
                  kk2=kk+nn
                  Rffr(kk2)=Rffr(kk2)-weights(i+nfdata,n)*Rfh(nn,i)
                  
                  !j=n*(n-1)/2+nn
                  !!Rffr(j)=Rffr(j)-wts(i+nfdata)*Rfh(nn,i)
                  !Rffr(j)=Rffr(j)-weights(i+nfdata,n)*Rfh(nn,i)
              enddo
          enddo
          
          ! Avoid multipling error when the integer is too huge.
          kk2=kk+n
          if(Rffr(kk2).lt. 0.0) Rffr(kk2)=0.0
          Rffr_dia(n)=Rffr(kk2)
          
          !i=n*(n-1)/2+n
          !if(Rffr(i).lt. 0.0) Rffr(i)=0.0
          !Rffr_dia(n)=Rffr(i)
      enddo
      
      call MPI_BARRIER(MPI_COMM_WORLD,ierr) 
      !call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_estf(nprocs,Rffr_dia,nmat)
      call SendInfo_r8_Rffr2(nprocs,Rffr,nmat,isize)
      !call SendInfo_r8_Rffr_dia(nprocs,Rffr_dia,nmat,isize)
      call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      
      ! Bugs in SendInfo_r8_Rffr_dia, need to be fixed. yuli 2018.07.23
      do n=1,nmat
          
          ! Avoid multipling error when the integer is too huge.
          kk=0
          m=mod(n-1,3) ! remainder 
          k=(n-1-m)/3
          do i=1,2
              kk=kk+n*k
          enddo
          kk=kk+n*(k+m)
          kk=kk/2+n
          Rffr_dia(n)=Rffr(kk)
          
          !i=n*(n-1)/2+n
          !Rffr_dia(n)=Rffr(i)
      enddo
!**********************************************************************************************
  
      return
      endsubroutine
!*****************************************************************************************
!*****************************************************************************************   
      ! Rubin added
      subroutine cokrig1_zone_fft(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata, hdata,nmat,nfphw,porw,model,var,cx,cy,iter,
     *   nnode,nsolver,Estf,
     *   ncompfft,Rffr_fft,Rffr_dia,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,nprocs,myrank)
	USE material
      implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd
      parameter(maxnd=20000)
      
	integer maxnhwdata,nfphw,nus
      character*2 porw(maxnhwdata)
      
      integer nmat,nelem,nfdata,model,lfdata(nmat)
	integer nsolver,iter
	integer MatGridNum,Nodmat(Nelem,9)
      integer int,ipvt(nfphw),i,j,n,nn,itask,ka,kb,minind,ind
      
	real*8 covmod,est,sumff,tmpf,tmpp
	real*8 sumfh,x(nnode),y(nnode), tmp
      real*8 Rfh(nmat,maxnhwdata),zv(nfphw),
     c Rhh(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),v(nfphw,nfphw),x2(nfphw),wts(nfphw)
      real*8 cx,cy,var,xnc,ync,xnnc,ynnc
      real*8 Estf(nmat)
      real*8 fdata(maxnd,2),ferr,initk(nmat)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 MatCenter(Nmat,4)
	integer nnode
      
      ! Rffr fft compression
      integer ncompfft
      real*8 Rffr_tmp(nmat),Rffr_fft(ncompfft,3,nmat),
     & Rffr_spec(ncompfft,3)
      real*8 Rffr_dia(nmat)
      
      ! LU Decomposition
      real*8 L(nfphw,nfphw),U(nfphw,nfphw) ! Could store half of matrix as Rffr !!! Yu-Li 2017.05.02
      
      !
      do i=1,nfphw
          do j=1,nfphw
              a(i,j)=0
          enddo
          b(i)=0
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
         do j=1,maxnhwdata
            !if(porw(j).eq.'p')then
               MatGridNum = nodmat(nint(fdata(i,1)),5)
               a(i,j+nfdata)=Rfh(MatGridNum, j)
            !else
            !   go to 13
            !endif   
            a(j+nfdata,i)=a(i,j+nfdata)
         enddo
      enddo
      
      !Rff
      do i=1,nfdata            !number of hard data
         do j=i,nfdata
            ka=lfdata(i)
            kb=lfdata(j)
            xnc=MatCenter(ka,2)
            ync=MatCenter(ka,3)
            xnnc=MatCenter(kb,2)
            ynnc=MatCenter(kb,3)
            a(i,j)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
            a(j,i)=a(i,j)
         enddo
      enddo
      do i=1,nfdata            !number of hard data
         a(i,i)=a(i,i)+ferr
      enddo
      
      !Rhh
      do i=1,maxnhwdata
         do j=i,maxnhwdata
            a(i+nfdata,j+nfdata)=Rhh(i,j)
            a(j+nfdata,i+nfdata)=Rhh(i,j)
         enddo
      enddo
            
          ! Solve inverse A one time only, parallel, update Rffr
          ! Solve inverse A. Stored in v.
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          if(myrank==0) call cpu_time(tmp)
          !CALL MIGS_para(A,nfphw,v,ipvt,nprocs,myrank)
          ! yu-li added 2016.12.31 start
          ! Inverse() is faster than MIGS() on both without and with parallel.
          ! With parallel is about twice faster.
          ! Without parallel is about the same or slightly faster.
          !CALL inverse(a,v,nfphw,nprocs,myrank)
          ! Using Cholesky LU decomposition
          call CholeskyL_para2(a,nfphw,L,U,nprocs,myrank)
          ! yu-li added 2016.12.31 end
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          if(myrank==0) call cpu_time(est)
          if(myrank==0) write(*,*) 'Inv Rhh',(est-tmp)/60,'min'
          !CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          !stop
          
          call para_range(1,nmat,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nmat
* estimation location cross-covariance vector at this element
              xnc=MatCenter(n,2)
              ync=MatCenter(n,3)
              do i=1,nfdata
                  ka=lfdata(i)             !lfdata is element (block) number
                  xnnc=MatCenter(ka,2)
                  ynnc=MatCenter(ka,3)
                  b(i)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
              enddo
         
              do i=1,maxnhwdata
                  b(i+nfdata)=Rfh(n,i)                
              enddo
              
              ! Solve krig weighting wts=inverse(Rhh)*Rfh
              ! Ld=Rfh
              ! U*wts=d
              call LUdecomp2(nfphw,L,U,b,wts)
            
              est=0.
              do i=1,nfdata
                  ! Convert hard data from normal scale to perturbation ln.
                  tmpf=log(fdata(i,2))-log(initk(nint(fdata(i,1))))
                  est=est+wts(i)*tmpf
              enddo
              ! Use perturbation when doing cokriging.
              ! Why we use perturbation when doing cokriging? yu-li
              do i=1,maxnhwdata
                  est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))
              enddo  
              Estf(n)=est
         
*------ Calculate residual Rffr covariance matrix
              ! Decompression
              Rffr_spec(:,:)=Rffr_fft(:,:,n)
              call fft(Rffr_tmp,nmat,-1,Rffr_spec,ncompfft)
              
              do nn=1,nmat
                  sumff=0.
                  do i=1,nfdata
                      ka=lfdata(i)
                      tmpf=wts(i)*Rffr_tmp(ka)
                      sumff=sumff+tmpf
                  enddo
                  sumfh=0.
                  do i=1,maxnhwdata
                     tmpp=wts(i+nfdata)*Rfh(nn,i)
                     sumfh=sumfh+tmpp                                   
                  enddo
  		        Rffr_tmp(nn)=Rffr_tmp(nn)-sumff-sumfh
              enddo
              if(Rffr_tmp(n).lt. 0.0) Rffr_tmp(n)=0.0
              Rffr_dia(n)=Rffr_tmp(n)
              
              ! Compression
              call fft(Rffr_tmp,nmat,1,Rffr_spec,ncompfft)
              Rffr_fft(:,:,n)=Rffr_spec(:,:)
          enddo
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,Estf,nmat) 
          call SendInfo_r8_Rffr_fft(nprocs,Rffr_fft,nmat,ncompfft)
          call SendInfo_r8_estf(nprocs,Rffr_dia,nmat)   	
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
  
      return
 13   write(*,*)'Error in subroutine COKRIG1.f'
      return
      endsubroutine cokrig1_zone_fft
!*****************************************************************************************
!*****************************************************************************************   
      ! Rubin added
      subroutine cokrig1_zone_pump(nfdata,nhwdata,Rfh_zone,Rhh_zone,x,y,
     *   fdata,hdata,nmat,nfphw,porw,model,var,cx,cy,xd,yd,iter,
     *   nnode,nsolver,estf_zone,Rffr_zone,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,MatCenter,nelem,ntpump,pumpt,
     *   cz,pumptCenter,pdata_In_pumpt,
     *   Nmat2,node_to_be_est_pump,initk,hdatait)
	USE material
      implicit none
      EXTERNAL :: printmessage
	integer maxnd,maxct,maxnhwdata,nfphw,i,n,itask,j,nus
      parameter(maxnd=20000,maxct=100)
      character*2 porw(maxnhwdata)
      integer nmat,nfdata,model,lfdata(maxnd),ipvt(nfphw),nelem
	integer nhwdata,ka,kb,nsolver,minind,ind,iter
	integer nn, MatGridNum, Nodmat(Nelem,9), int
	real*8 covmod,est,xnnc,ynnc,sumff,wumfh,tmpf,tmpp,tmpw
	real*8 sumfh,xloc,yloc,x(nnode),y(nnode), tmp
      real*8 zv(nfphw),
     c Rhh_zone(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),v(nfphw,nfphw),x2(nfphw),wts(nfphw)
      real*8 cx,cy,var,xd(maxnd),yd(maxnd),xnc,ync
      real*8 fdata(maxnd,2),ferr,hdata(maxnhwdata,2)
	real*8 MatCenter(Nmat2,3)
	integer nnode,Nmat2
      
      integer ntpump,k,kk,mm,mmm,row
      real*8 covmod3d,znc,znnc,cz,pumpt(maxnd),pumptCenter(maxnd)
      integer pdata_In_pumpt(maxnd)
      integer node_to_be_est_pump(nmat)
      
      real*8 Rfh_zone(nmat*ntpump,maxnhwdata),estf_zone(nmat*ntpump)
      real*8 Rffr_zone(nmat*ntpump*(nmat*ntpump+1)/2)
      
      real*8 initk(nmat),hdatait(maxnhwdata)
      
      !
      do i=1,nfphw
          do j=1,nfphw
              a(i,j)=0
          enddo
          b(i)=0
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
         do j=1,nhwdata
            !if(porw(j).eq.'p')then
            !   MatGridNum = nodmat(nint(fdata(i,1)),5)
            !   a(i,j+nfdata)=Rfh_zone(MatGridNum, j)
             a(i,j+nfdata)=
     & Rfh_zone((pdata_In_pumpt(i)-1)*nnode+nint(fdata(i,1)),j)
            !else
            !   go to 13
            !endif   
            a(j+nfdata,i)=a(i,j+nfdata)
         enddo
      enddo
      
      !Rff
      do i=1,nfdata            !number of hard data
         do j=i,nfdata
            ka=lfdata(i)
            kb=lfdata(j)
    !        a(i,j)=covmod(xd(ka),xd(kb),yd(ka),
    ! +           yd(kb),cx,cy,var,model)
            a(i,j)=covmod3d(xd(ka),xd(kb),yd(ka),
     +           yd(kb),cx,cy,var,model,
     &           pumptCenter(ka),pumptCenter(kb),cz)
            if(i.eq.j) a(i,j)=
     +              a(i,j)+ferr
            a(j,i)=a(i,j)
         enddo
      enddo
      
      !Rhh
      do i=1,nhwdata
         do j=i,nhwdata
            a(i+nfdata,j+nfdata)=Rhh_zone(i,j)
            a(j+nfdata,i+nfdata)=Rhh_zone(i,j)
         enddo
      enddo
      
      ! dsvdcmp: Double precision version of svdcmp.
      ! svdcmp: Singular Value Decomposition.
      ! Please check numerical recipes for more detail.
      if(nsolver.eq.2) call dsvdcmp(a,nfphw,nfphw,nfphw,nfphw,zv,v)
      minind =9999999
* cokrig an estimate for each element

	nus=4
	IF(NODMAT(nelem,4).EQ.0) NUS=3
      do k=1,ntpump
      do n=1,nmat
		xnc=MatCenter(node_to_be_est_pump(n),2)
		ync=MatCenter(node_to_be_est_pump(n),3)
          
          znc=pumptCenter(k)
         
* estimation location cross-covariance vector at this element
         do i=1,nfdata
            ka=lfdata(i)             !lfdata is element (block) number
    !        b(i)=covmod(xnc,xd(ka),ync,yd(ka),
    ! +                 cx,cy,var,model)
            b(i)=covmod3d(xnc,xd(ka),ync,yd(ka),
     +                 cx,cy,var,model,
     &                 znc,pumptCenter(ka),cz)
         enddo
         
         
         do i=1,nhwdata
            !if(porw(i).eq.'p')then
               b(i+nfdata)=Rfh_zone((k-1)*nmat+n,i)
            !else
            !   go to 13
            !endif                  
         enddo
      
         if(nsolver.eq.2)then
            
            ! a*x2=b
            ! Return cokrig weighting x2
            call dsvbksb(a,zv,v,nfphw,nfphw,nfphw,nfphw,b,x2)
            
            est=0.
            wts(:)=x2(:)
            do i=1,nfdata
               tmpf=fdata(i,2)-initk(nint(fdata(i,1)))
               est=est+wts(i)*tmpf
            enddo   
            do i=1,nhwdata
               est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))             ! key
            enddo
         elseif(nsolver.eq.1)then   
            itask=(k-1)*nmat+n
		
            call dgefs(a,nfphw,nfphw,b,itask,ind,zv,ipvt)
            if(ind.lt.minind) minind=ind
            est=0
            wts(:)=b(:)
            do i=1,nfdata
               tmpf=fdata(i,2)-initk(nint(fdata(i,1)))
               est=est+wts(i)*tmpf
            enddo   
            do i=1,nhwdata
               est=est+wts(i+nfdata)*(hdata(i,2)-hdatait(i))
              ! if(n.eq.1) then
               !write(39,*) i, b(i+nfdata), hdata(i,2)
               !endif
            enddo
         else
          call printmessage('check sle.con nsolver, should be 1 or 2')
            return
         endif   
         estf_zone((k-1)*nmat+n)=est
      !   if (n.eq.1) then
!         print *, 'cokrig1   estf(1)', estf(1)
       !  endif
* calculate residual Rffr covariance matrix   
         !if(iter.eq.1)then
            do kk=1,k ! Estimate pumping yuli 2016.05.17
              if(kk<k) then
                row=nmat
              else
                row=n
              endif
            do nn=1,row ! only from left to diagnoal terms are calculated
               xnnc=MatCenter(node_to_be_est_pump(nn),2)  !material block center X
               ynnc=MatCenter(node_to_be_est_pump(nn),3)  !material block center Y
               
               znnc=pumptCenter(kk)
               
               mm=(k-1)*nmat+n
               mmm=(mm*(mm-1))/2 + (kk-1)*nmat+nn
        
               sumff=0.
               sumfh=0.
               do i=1,nfdata
                  ka=lfdata(i)
    !              tmpf=wts(i)*covmod(xnnc,xd(ka),ynnc,yd(ka),
    ! c                 cx,cy,var,model)
                  tmpf=wts(i)*covmod3d(xnnc,xd(ka),ynnc,yd(ka),
     c                 cx,cy,var,model,znnc,pumptCenter(ka),cz)
                  sumff=sumff+tmpf
               enddo
		      Rffr_zone(mmm)=Rffr_zone(mmm)-sumff

               do i=1,nhwdata
                  !if(porw(i).eq.'p')then
                     tmpp=wts(i+nfdata)*Rfh_zone((kk-1)*nmat+nn,i)
                     sumfh=sumfh+tmpp
                  !else
                  !   go to 13
                  !endif                                    
               enddo
!               Rffr(n,nn)=Rffr(n,nn)-sumfh-sumfw
  		     Rffr_zone(mmm)=Rffr_zone(mmm)-sumfh

          if(mm.eq.((kk-1)*nmat+nn) .and. Rffr_zone(mmm).lt. 0.0) then
!               write(*,*) 'warning! Rffr(n,n).lt.0, Rffr(n,n)=0.0'
!               write(*,*) 'n=',n,'nn=', nn, 'Rffr(n,nn)=', Rffr(n,nn)
               Rffr_zone(mmm)=0.0
               endif
               enddo
            enddo   
         !endif 
      enddo
      enddo
!      if(nsolver.eq.1)
!     * write(*,*) 'cokriged f solution significant digits',minind
            !open(777,file="Rppr.dat")
            !do i=1,nmat*ntpump*(nmat*ntpump+1)/2
            !  write(777,*) Rffr_zone(i)
            !enddo
            !close(777)
  
      return
 13   write(*,*)'Error in subroutine COKRIG1.f'
      return
      endsubroutine cokrig1_zone_pump   
!*****************************************************************************************
!*****************************************************************************************
      ! Rubin added
      subroutine cokrig1_zone2(nfdata,Rfh,Rhh,x,y,hdatait,initk,
     *   fdata,hdata,nmat,nfphw,porw,
     *   nnode,nsolver,Estf,Rffr,isize,Rffr_dia,lfdata,ferr,maxnhwdata,
     *   printmessage,nodmat,nelem,nprocs,myrank)
	USE material
      implicit none
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer maxnd
      parameter(maxnd=20000)
      
	integer maxnhwdata,nfphw,nus
      character*2 porw(maxnhwdata)
      
      integer nmat,nelem,nfdata,model,lfdata(Nmat)
	integer nsolver
	integer MatGridNum,Nodmat(Nelem,9)
      integer i,j,n,nn,ka,kb
      
	real*8 est,sumff,tmpf,tmpp
	real*8 sumfh,x(nnode),y(nnode),tmp
      real*8 Rfh(nmat,maxnhwdata),
     c Rhh(maxnhwdata,maxnhwdata)
      real*8 a(nfphw,nfphw),b(nfphw),wts(nfphw)
      real*8 Estf(nmat)
      real*8 fdata(maxnd,2),ferr,initk(nmat)
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
      integer*8 isize
	real*8 Rffr(isize),Rffr_hard(nmat,nfdata)
      real*8 Rffr_dia(nmat)
	integer nnode
      
      integer MethodFlag
      
      ! LU Decomposition
      ! Store U in A matrix
      real*8 L(nfphw,nfphw)
      
      ! QR decomposition
      real*8 c(nfphw),d(nfphw)
      
      
      !Rff
      do i=1,nfdata            !number of hard data
          ka=lfdata(i)
          !xnc=MatCenter(ka,2)
          !ync=MatCenter(ka,3)
          do j=i,nfdata
              kb=lfdata(j)
              !xnnc=MatCenter(kb,2)
              !ynnc=MatCenter(kb,3)
              !a(i,j)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
              n=ka*(ka-1)/2+kb
              a(i,j)=Rffr(n)
              a(j,i)=a(i,j)
          enddo
      enddo
      do i=1,nfdata            !number of hard data
         a(i,i)=a(i,i)+ferr
      enddo
      
      ! Backup old Rffr associated with hard data element.
      do i=1,nmat
          do j=1,nfdata
              ka=lfdata(j) 
              if(ka>=i) then
                  n=ka*(ka-1)/2+i
              else
                  n=i*(i-1)/2+ka
              endif
              Rffr_hard(i,j)=Rffr(n)
          enddo
      enddo
      
      !Rfh
      !lfdata(i):data sequence number
      !fdata(i,1):element (block) number
      !fdata(i,2):Perturbation of conductivity data value,f=lnK-lnF
      !nfdata: number of f data  
      do i=1,nfdata
          MatGridNum = nodmat(nint(fdata(i,1)),5)
          do j=1,maxnhwdata
              a(i,j+nfdata)=Rfh(MatGridNum,j)  
              a(j+nfdata,i)=a(i,j+nfdata)
          enddo
      enddo
      
      !Rhh
      do j=1,maxnhwdata
         do i=1,maxnhwdata
            a(i+nfdata,j+nfdata)=Rhh(i,j)
         enddo
      enddo
            
!**********************************************************************************************
      MethodFlag=2
      if(MethodFlag==2) then
          ! Using LU decomposition
          if(myrank==0) call cpu_time(tmp)
          ! Rhh=LU
          ! Using Doolittle LU decomposition
          !call LUdecomp1(a,nfphw,L,U)
          !call LUdecomp1_1(a,nfphw,L,U,nprocs,myrank)
          ! Using Cholesky LU decomposition
          !call CholeskyL_para2(a,nfphw,L,U,nprocs,myrank)
          call CholeskyL_para3(a,nfphw,L,nprocs,myrank,MethodFlag)
          if(MethodFlag==3) then
              ! Using QR decomposition
              call QRdecomp(a,nfphw,c,d,MethodFlag,nprocs,myrank)
              if(MethodFlag==4) then
                  ! Rhh is singular
                  if(myrank==0) write(*,*) 'Rhh is singular. Stop'
                  CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
                  stop
              endif
              ! Constract R matrix
              L(:,:)=a(:,:)
              do i=1,nfphw
                  L(i,i)=d(i)
              enddo
          endif
          
          CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
          if(myrank==0) call cpu_time(est)
          if(myrank==0) write(*,*) 'LU Rhh',(est-tmp)/60,'min'
          
          call para_range(1,nmat,nprocs,myrank,istart,iend)
          do n=istart,iend
          !do n=1,nmat
* estimation location cross-covariance vector at this element
		    !xnc=MatCenter(n,2)
		    !ync=MatCenter(n,3)
              do i=1,nfdata
                  !ka=lfdata(i)             !lfdata is element (block) number
                  !xnnc=MatCenter(ka,2)
                  !ynnc=MatCenter(ka,3)
                  !b(i)=covmod(xnc,xnnc,ync,ynnc,cx,cy,var,model)
                  !if(ka>=n) then
                  !    nn=ka*(ka-1)/2+n
                  !else
                  !    nn=n*(n-1)/2+ka
                  !endif
                  !b(i)=Rffr(nn)
                  b(i)=Rffr_hard(n,i)
              enddo
         
              do i=1,maxnhwdata
                  b(i+nfdata)=Rfh(n,i)                
              enddo
              
              ! Solve krig weighting
              if(MethodFlag==2) then
                  ! Using Cholesky LU decomposition
                  ! Ld=Rfh
                  ! U*wts=d
                  call LUdecomp2(nfphw,L,a,b,wts)
              elseif(MethodFlag==3) then
                  ! Using QR decomposition
                  ! Q'*Rfh=d
                  ! R*wts=d
                  call qrsolv(a,nfphw,c,b)
                  call LUdecomp3(nfphw,L,b,wts)
              endif
              
              est=0.
              do i=1,nfdata
    !              ! Convert hard data from normal scale to perturbation ln.
    !              tmpf=
    ! & log(fdata(i,2))-log(satk_MatGrid(1,nint(fdata(i,1))))
                  tmpf=log(fdata(i,2))-log(initk(nint(fdata(i,1))))
                  est=est+wts(i)*tmpf
              enddo
              ! Use perturbation when doing cokriging.
              ! Why we use perturbation when doing cokriging? yu-li
              do i=1,maxnhwdata
                  tmpf=(hdata(i,2)-hdatait(i))
                  est=est+wts(i+nfdata)*tmpf
              enddo  
              Estf(n)=est
         
*------ Calculate residual Rffr covariance matrix
              do nn=1,n ! only from left to diagnoal terms are calculated
                  
                  sumff=0.
                  !xnc=MatCenter(nn,2)
                  !ync=MatCenter(nn,3)
                  do i=1,nfdata
                      !ka=lfdata(i) 
                      !xnnc=MatCenter(ka,2)
                      !ynnc=MatCenter(ka,3)
                      !est=covmod(xnc,xnnc,ync,ynnc,
    ! c                    cx,cy,var,model)
                      !tmpf=wts(i)*est
                      !if(ka>=nn) then
                      !    j=ka*(ka-1)/2+nn
                      !else
                      !    j=nn*(nn-1)/2+ka
                      !endif
                      !tmpf=wts(i)*Rffr(j)
                      tmpf=wts(i)*Rffr_hard(nn,i)
                      sumff=sumff+tmpf
                  enddo
                  !sumff=0.
                  !do i=1,nfdata
                  !    ka=lfdata(i)
                  !    tmpf=wts(i)*Rffr(nn*(nn-1)/2+ka)
                  !    sumff=sumff+tmpf
                  !enddo
                  
                  sumfh=0.
                  ! Put Rsh matrix into cache (not RAM) first to reduce 
                  ! the number of update of cache (cache miss).
                  do i=1,maxnhwdata
                      b(i)=Rfh(nn,i)
                  enddo 
                  do i=1,maxnhwdata
                     tmpp=wts(i+nfdata)*b(i)
                     sumfh=sumfh+tmpp                                   
                  enddo
                  i=n*(n-1)/2+nn
  		        Rffr(i)=Rffr(i)-sumff-sumfh
              enddo
              i=n*(n-1)/2+n
              if(Rffr(i).lt. 0.0) Rffr(i)=0.0
              Rffr_dia(n)=Rffr(i)
          enddo
          
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
          call SendInfo_r8_estf(nprocs,Estf,nmat) 
          call SendInfo_r8_Rffr(nprocs,Rffr,nmat,isize)
          call SendInfo_r8_estf(nprocs,Rffr_dia,nmat)
          call MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif ! End of if (MethodFlag==1) then
!**********************************************************************************************
  
      return
      endsubroutine cokrig1_zone2