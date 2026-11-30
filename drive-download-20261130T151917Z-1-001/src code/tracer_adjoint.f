      
      subroutine VariableSatAdjoint_Tracer(A,B,DECOMP,
     * PVEC,QVEC,RVEC,SVEC,XVEC,cang,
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
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,Epsv,PULSE,Angnrm,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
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
      
      integer i,j,k,m,n,ii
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
      real*8 Q3ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 time_start,time_end
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 dt_adj(nts_inv)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3),Q3(nnode)
      
      ! Solute Balance
      real*8 BLC
      
      ! DNAPL
      real*8 KN
      
      ! Solute Adjoint
      integer AdjFlag,samptime,LocType
      
      ! Forward solver parallel
      integer ForParaFlag
      
      ! River
      integer, allocatable :: river(:,:),nriver(:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nnriver,max_nriver
      real*8 x1,x2,y1,y2,dist,dist2,dist3,tmp
      !integer m,mm
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! Tracer
      integer iflag,Nodel(Nnode,64),Kodec(nnode)
      real*8 Conc(nnode),Concp(nnode),Concpn(nnode),Cs(nnode),
     & Solflx(nnode),cms(nnode,nts_inv),
     & Xic,Epsc,Epsv,PULSE,Angnrm(nnode)
      real*8 sumd,sumkd,c(nnode),ccc(nnode,nts),adjic(nnode,nts_inv),
     & adj_c(nnode,nts_inv),
     & Q1_tmp2(nnode),Q2_tmp2(nnode),Q1_tmp3(nnode),Q2_tmp3(nnode)
      real*8 Aq(Nnode,Mband),Bq1(Nnode),Bq2(Nnode)
      integer n1,n2,n4
      real*8 dx,dy
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      
      ! River
      open(unit=90,file='river.dat')
      read(90,*) nnriver
          
      if(allocated(nriver)) deallocate (nriver)
      allocate(nriver(nnriver))
          
      max_nriver=0
      do i=1,nnriver
          read(90,*) nriver(i)
          if(nnriver>max_nriver) max_nriver=nriver(i)
          do j=1,nriver(i)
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
          read(90,*) nriver(j)
	    ! Read data
          do i=1,nriver(j)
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
        
          
      if(fflag==1 .or. tsflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
            
        sumd = 0.
        DO i = 1 , Nmat
          ! Yu-Li 2016.01.11 Separate material and computational grid start
          !sumd = sumd + DLONG(i) + DTR(i) + DMOL(i)
          sumd = sumd + DLONG_MatGrid(i) + DTR_MatGrid(i) 
     &                + DMOL_MatGrid(i)
          ! Yu-Li 2016.01.11 Separate material and computational grid end
        ENDDO
        sumkd = sumd + AK1 + AK2 + AK3
        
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
      
                
                
                
                
              do j=1,nnode
                !p1(j)=0. !&& turn off
                
                  !&&
			    Concp(j)=0.0
                  Concpn(j)=0.0
			    adj_0(j)=0.0
			    cs(j)=0.0
		        solflx(j)=0.0
                
              enddo
      
      !&&
	AdjFlag=1
	!KSTDY=1 ! kprob==3
	!TIME=1
      
* solve adjoint state backwards in time from data collection time to 
* initial condition time.  
            
          toltime=timehdata(nob(i,notime(i))-1+ndb) !!! Unsat. yuli test
          !toltime=timehdata(nob(i,kk)-1+ndb) !!! Unsat. yuli test
            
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
          !typehdata=porw(nob(i,kk)-1+ndb) !porw(nob(i,kk)-1+ndb) !!! Unsat. yuli test
          typehdata=porw(i)
          nt=1
          do while( toltime>=0)
              
          !!! Unsat. yuli test start
          !&& trun off start
          !do k=1,nfor
          !	if(toltime-fortime(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !do k=1,maxnhwdaet
          !	if(toltime-outtim(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          !&& turn off end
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
          !&&
          ! The followings are from: 
          ! Yeh, T.-C. J., and Zhu, J. (2007), Hydraulic/partitioning tracer tomography for characterization of 
          ! dense nonaqueous phase liquid source zones, Water Resour. Res., 43, W06435, doi:10.1029/2006WR004877.
          ! Eqs 14 and 15.
          ! The formula are different than those in Sun and Yeh 198x or 199x. Why?
          
          ! Part 1
          ! Advection
          do k=1,maxnhwdaet
          	if(toltime-outtim(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              Q1(j)=-Q1ms(j,k)
              Q2(j)=-Q2ms(j,k)
              Q3(j)=-Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          
    !      !! 3d original code, need to modify.
    !		CALL MOVE(AK3,CP,C1,DT,KODEC,NELEM,NNODE,NODMAT,NODEL,Q1,Q2,Q3,
    ! *            TN,X,Y,Z,KN)
          ! Input Concp, return Concpn.
          IF(Iflag==1) then
              if(ModDims23==2) 
     & CALL MOVE2(AK3,Concp,Concpn,tdt,Kodec,Nelem,Nnode,
     & Locate,Nodel,Nodmat,Q1,Q2,Tn,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
              
          KN=0 ! DNAPL
    !      if(ModDims23==3) 
    ! & CALL MOVE_3D(Concpn,Concp,tdt,Kodec,NELEM,
    ! * NNODE,NODMAT,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN)
          if(ModDims23==3) 
     & CALL MOVE2_3D(Concpn,Concp,tdt,Kodec,NELEM,
     * NNODE,NODMAT,Locate,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          !Concpn=Concp
              
          ! River
          ! Track conc. of river node along the river
          do ii=1,nnriver
              do j=nriver(ii),2,-1
                  n=river(j,ii) ! River node
                  
                  tmp=sqrt(q1(n)**2+q2(n)**2) ! velocity
                  dist=tmp*tdt
                  
                  x1=x(n)
                  y1=y(n)
                  
                  ! Find nearest upstream node
                  do k=j-1,1,-1
                      m=river(k,ii) ! River node, upstream
                      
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
                      mm=river(k+1,ii)
                      dist3=sqrt((x1-x(mm))**2+(y1-y(mm))**2)
                      Concpn(n)=(Concp(m)-Concp(mm))/(dist2-dist3)*
     & (dist-dist3)+Concp(mm)
                  endif
              enddo
          enddo
          
          endif
          
          !sumkd=0 !!!
          !IF ( sumkd/nmat<1.E-4 ) THEN
          !    ! Advection dominated neglect dispersion.
          !    DO j = 1 , Nnode
          !        adj_0(j) = Concpn(j)
          !        Concp(j) = adj_0(j)
          !    ENDDO
          !ELSE
              !Solve dispersive part
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              Q3(j)=Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          ! Assume fully sat
          do j=1,nelem
              te(j)=0
              do k=1,nus
                  n=nodmat(j,k)
                  te(j)=te(j)+tn(n)
              enddo
              te(j)=te(j)/nus
          enddo
          
          !if(ModDims23==3) Q3(:)=Q3ms(:,k)
    !      !! 3d original code, need to modify.
    !		 call CONCNT(AK1,AK2,AK3,BLC,adj_0,CP,PULSE,CS,C1,DT,EPSC,
    ! *          KODEC,LA,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,NODMAT,
    ! *          NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,VLAMDA,X,XIC,Y,Z,KN,
    ! *          AdjFlag,lochdata,samptime,LocType)
          
            ! Input Concp,Concpn,Cs, return adj_0 and Concp.
            ! adj_0 and Concp store the same values after return.
          !!! Perfaps move src and ax=b out form the subroutine.
              if(ModDims23==2) 
     & CALL CONCNT(A,B,adj_0,Concp,Concpn,Cs,Decomp,tdt,Epsc,
     & Kfltyp,Kodec,Kprob,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,
     & Nodmat,Ntotal,Pvec,Qvec,Q1,Q2,Rvec,Solflx,Svec,Te,
     & X,Xic,Xvec,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,time)
          
          LocType=1
              if(ModDims23==3) 
     & call CONCNT_3D(A,B,BLC,adj_0,Concpn,PULSE,CS,Concp,tdt,EPSC,
     * Kodec,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,
     * NODMAT,NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,X,XIC,Y,Z,
     * KN,
     * AdjFlag,lochdata,LA,time,LocType,
     & ForParaFlag,nprocs,myrank)
          !endif
      
	  do j=1,nnode
		adj_c(j,la)=adj_0(j)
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
            if(toltime<0.0001*tdt) toltime=0
            inversetime(la)=toltime   
			ddt=ddt*dtmul
              if(ddt>dtmax) ddt=dtmax
         enddo ! End of do while( toltime>=0)
                
                
          ! Part 2
		  do kk=1,notime(i) !!! Unsat. yuli test
                
              
      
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
          !&& trun off start
          !do k=1,nfor
          !	if(toltime-fortime(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !do k=1,maxnhwdaet
          !	if(toltime-outtim(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          !&& turn off end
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
          
        ! Part 2
        if(fflag/=1) then
		do j=1,nnode
			adj_f(j,la)=0.0
		enddo
        else
            
	  do j=1,nnode
		adj_0(j)=adj_c(j,la)
        enddo
            
          do k=1,nfor
          	if(toltime-fortime(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              p(j)=pms(j,k)
              p1(j)=0.
              c(j)=cms(j,k)
          enddo
          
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
    !  if(ModDims23==2)
    ! & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
    ! & Kfltyp,lochdata,typehdata,
    ! & x,y,p,Q1,Q2)
    !  if(ModDims23==3)
    ! & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
    ! & Kfltyp,lochdata,typehdata,
    ! & x,y,p,Q1,Q2)
      !! 3d original code, need to modify for 2d.
      ! check paper what those functions are in this subroutine......
      ! Where is the dc/dh???
      ! Does dc/dh=0?
      if(ModDims23==2) then
          ! K*adjc*dc
          CALL INFLUX_tracerAdj(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
     & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
     & Ntotal,C,Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,
     & unconfined,Adj_0)
          ! d(K*adjc*dc), x direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q1,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! d(K*adjc*dc), y direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q2,
     & Pvec,Q,Qvec,Q1_tmp3,Q2_tmp3,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          do j=1,nnode
              B(j)=B(j)-(Q1_tmp2(j)+Q2_tmp3(j))*144
          enddo
          
          ! d(K*adjc*dc)
    !      if(ModDims23==2)
    ! & CALL MATRIX_f2(Cang,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
    ! &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
    ! &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined,
    ! & Adj_0,c)
          
          ! Does dc/dh=0?
    !      if(time==1)
    ! & B(lochdata)=B(lochdata)+1/tdt*144
          
      endif
      ! d(K*adjc*dc)
      if(ModDims23==2) 
     & call adjointTracerSource2D(nelem,nnode,nodmat,C,Adj_0,B,x,y,z)
      
      if(ModDims23==2) then
      ! Does dc/dh=0?
      ! dc/dh=dc/dq * dq/dh
      ! dq1/dh=k/dx
      ! K*adjc*del(c)/dx+K*adjc*del(c)/dy
      ! dc/dq=adjc*del(c)
      if(time==1) then
          ! K*adjc*del(c)
          CALL INFLUX_tracerAdj(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
     & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
     & Ntotal,C,Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,
     & unconfined,Adj_0)
          n=Nodel(lochdata,Locate(lochdata)) ! element number
          n1=nodmat(n,1)
          n2=nodmat(n,2)
          n4=nodmat(n,4)
          dx=x(n2)-x(n1)
          dy=y(n4)-y(n1)
          B(lochdata)=B(lochdata)+
     & (Q1_tmp2(lochdata)/dx+Q2_tmp2(lochdata)/dy)/tdt*144 !*144
      endif
          
          ! Assume Dlong=Dtr
          ! k*Dlong/theta*dc
          Te(:)=1 !!! Need to check where is the theta in the transport eq.
                  !!! Looks like in the code it is d(theta*c)/dt???
          CALL INFLUX_tracerAdj2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
     & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
     & Ntotal,C,Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,
     & unconfined,Te)
          ! d(adjc)
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,adj_0,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! k*Dlong/theta*dc*d(adjc)
          do j=1,nnode
              Q1(j)=Q1(j)*Q1_tmp2(j) ! x direction
              Q2(j)=Q2(j)*Q2_tmp2(j) ! y direction
          enddo
          ! d(k*Dlong/theta*dc*d(adjc)), x direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q1,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! d(k*Dlong/theta*dc*d(adjc)), y direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q2,
     & Pvec,Q,Qvec,Q1_tmp3,Q2_tmp3,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          do j=1,nnode
              B(j)=B(j)+(Q1_tmp2(j)+Q2_tmp3(j))*2*144 ! *2: Assume Dlong=Dtr
              !B(j)=B(j)-(Q1_tmp2(j)+Q2_tmp3(j))*144
          enddo
      endif
              
      if(ModDims23==3) 
     & call adjointTracerSource(nelem,nnode,nodmat,C,Adj_0,B,x,y,z)
      
		!call SPeCIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
          call SPeCIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Its,
     & P,p1,p1,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver(j),river_ic(:,j),S0(:,j),C0(:,j),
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
        endif
               !if(iout.ge.3)then
               !   write(39,*) la
               !   do j=1,nnode
               !      write(39,*) j,adj_f(j,la)
               !   enddo
               !endif
               
               if(dabs(toltime)<0.0001*dt) exit
            la=la+1
            toltime=toltime-tdt
            if(toltime<0.0001*tdt) toltime=0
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
         !!! Turn on after modify the integration !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,pms,ppp,adj_f,adji,
     * dt_adj,dtmul,dtmax)
          !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,cms,ccc,adj_c,adjic,
     * dt_adj,dtmul,dtmax)
         !!! Turn on after modify the integration !&&
          
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              !p(j)=pms(j,k)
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
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcf(i,nelem,nnode,nhwdata,samptime,nts,nus,dt,
    ! *              	nodmat,x,y,z,pms,pmsic,adj_f(:,0:samptime),nqs,
    ! *                    adj_c(:,0:samptime),Jcf(:,i),cms,KPROB,fflag)
			if(ModDims23==2) 
     & call SensiJfc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic)
    !          if(ModDims23==3) 
    ! & 
              endif
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
!	    if (tsflag==1) then
!            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
!            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
!     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
!          endif
          else
          if(tsflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcTheta(i,nelem,nnode,nhwdata,samptime,nts,nus,
    ! *                 	  dt,nodmat,x,y,z,adj_c(:,0:samptime),
    ! *                      Jcw(:,i),cms,cmic,ThetaFlag,
    ! *					   q1s,q2s,q3s,nqs)	
              endif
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
        
      if(fflag==1 .or. tsflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
            
        sumd = 0.
        DO i = 1 , Nmat
          ! Yu-Li 2016.01.11 Separate material and computational grid start
          !sumd = sumd + DLONG(i) + DTR(i) + DMOL(i)
          sumd = sumd + DLONG_MatGrid(i) + DTR_MatGrid(i) 
     &                + DMOL_MatGrid(i)
          ! Yu-Li 2016.01.11 Separate material and computational grid end
        ENDDO
        sumkd = sumd + AK1 + AK2 + AK3
        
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
                !p1(j)=0. !&& turn off
                
                  !&&
			    Concp(j)=0.0
                  Concpn(j)=0.0
			    adj_0(j)=0.0
			    cs(j)=0.0
		        solflx(j)=0.0
                
              enddo
      
      !&&
	AdjFlag=1
	!KSTDY=1 ! kprob==3
	!TIME=1
      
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
          !&& trun off start
          !do k=1,nfor
          !	if(toltime-fortime(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !do k=1,maxnhwdaet
          !	if(toltime-outtim(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          !&& turn off end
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
          !&&
          ! The followings are from: 
          ! Yeh, T.-C. J., and Zhu, J. (2007), Hydraulic/partitioning tracer tomography for characterization of 
          ! dense nonaqueous phase liquid source zones, Water Resour. Res., 43, W06435, doi:10.1029/2006WR004877.
          ! Eqs 14 and 15.
          ! The formula are different than those in Sun and Yeh 198x or 199x. Why?
          
          ! Part 1
          ! Advection
          do k=1,maxnhwdaet
          	if(toltime-outtim(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              Q1(j)=-Q1ms(j,k)
              Q2(j)=-Q2ms(j,k)
              Q3(j)=-Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          
    !      !! 3d original code, need to modify.
    !		CALL MOVE(AK3,CP,C1,DT,KODEC,NELEM,NNODE,NODMAT,NODEL,Q1,Q2,Q3,
    ! *            TN,X,Y,Z,KN)
          ! Input Concp, return Concpn.
          IF(Iflag==1) then
              if(ModDims23==2) 
     & CALL MOVE2(AK3,Concp,Concpn,tdt,Kodec,Nelem,Nnode,
     & Locate,Nodel,Nodmat,Q1,Q2,Tn,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
              
          KN=0 ! DNAPL
    !      if(ModDims23==3) 
    ! & CALL MOVE_3D(Concpn,Concp,tdt,Kodec,NELEM,
    ! * NNODE,NODMAT,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN)
          if(ModDims23==3) 
     & CALL MOVE2_3D(Concpn,Concp,tdt,Kodec,NELEM,
     * NNODE,NODMAT,Locate,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          !Concpn=Concp
              
          ! River
          ! Track conc. of river node along the river
          do ii=1,nnriver
              do j=nriver(ii),2,-1
                  n=river(j,ii) ! River node
                  
                  tmp=sqrt(q1(n)**2+q2(n)**2) ! velocity
                  dist=tmp*tdt
                  
                  x1=x(n)
                  y1=y(n)
                  
                  ! Find nearest upstream node
                  do k=j-1,1,-1
                      m=river(k,ii) ! River node, upstream
                      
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
                      mm=river(k+1,ii)
                      dist3=sqrt((x1-x(mm))**2+(y1-y(mm))**2)
                      Concpn(n)=(Concp(m)-Concp(mm))/(dist2-dist3)*
     & (dist-dist3)+Concp(mm)
                  endif
              enddo
          enddo
          
          endif
          
          !sumkd=0 !!!
          !IF ( sumkd/nmat<1.E-4 ) THEN
          !    ! Advection dominated neglect dispersion.
          !    DO j = 1 , Nnode
          !        adj_0(j) = Concpn(j)
          !        Concp(j) = adj_0(j)
          !    ENDDO
          !ELSE
              !Solve dispersive part
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              Q2(j)=Q2ms(j,k)
              Q3(j)=Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          ! Assume fully sat
          do j=1,nelem
              te(j)=0
              do k=1,nus
                  n=nodmat(j,k)
                  te(j)=te(j)+tn(n)
              enddo
              te(j)=te(j)/nus
          enddo
          
          !if(ModDims23==3) Q3(:)=Q3ms(:,k)
    !      !! 3d original code, need to modify.
    !		 call CONCNT(AK1,AK2,AK3,BLC,adj_0,CP,PULSE,CS,C1,DT,EPSC,
    ! *          KODEC,LA,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,NODMAT,
    ! *          NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,VLAMDA,X,XIC,Y,Z,KN,
    ! *          AdjFlag,lochdata,samptime,LocType)
          
            ! Input Concp,Concpn,Cs, return adj_0 and Concp.
            ! adj_0 and Concp store the same values after return.
          !!! Perfaps move src and ax=b out form the subroutine.
              if(ModDims23==2) 
     & CALL CONCNT(A,B,adj_0,Concp,Concpn,Cs,Decomp,tdt,Epsc,
     & Kfltyp,Kodec,Kprob,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,
     & Nodmat,Ntotal,Pvec,Qvec,Q1,Q2,Rvec,Solflx,Svec,Te,
     & X,Xic,Xvec,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,time)
          
          LocType=1
              if(ModDims23==3) 
     & call CONCNT_3D(A,B,BLC,adj_0,Concpn,PULSE,CS,Concp,tdt,EPSC,
     * Kodec,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,
     * NODMAT,NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,X,XIC,Y,Z,
     * KN,
     * AdjFlag,lochdata,LA,time,LocType,
     & ForParaFlag,nprocs,myrank)
          !endif
      
      !!! Adj_c of a well will be identical. ony need to calculate the longest time
	  do j=1,nnode
		adj_c(j,la)=adj_0(j)
        enddo
          
        ! Part 2
        if(fflag/=1) then
		do j=1,nnode
			adj_f(j,la)=0.0
		enddo
        else
            
          do k=1,nfor
          	if(toltime-fortime(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              p(j)=pms(j,k)
              p1(j)=0.
              c(j)=cms(j,k)
          enddo
          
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
    !  if(ModDims23==2)
    ! & CALL AdjointSource(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
    ! & Kfltyp,lochdata,typehdata,
    ! & x,y,p,Q1,Q2)
    !  if(ModDims23==3)
    ! & CALL AdjointSource3D(tdt,b,Kstdy,Nelem,Nnode,Nodmat,time,
    ! & Kfltyp,lochdata,typehdata,
    ! & x,y,p,Q1,Q2)
      !! 3d original code, need to modify for 2d.
      ! check paper what those functions are in this subroutine......
      ! Where is the dc/dh???
      ! Does dc/dh=0?
      if(ModDims23==2) then
          ! K*adjc*dc ! Zhu
          CALL INFLUX_tracerAdj(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
     & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
     & Ntotal,C,Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,
     & unconfined,Adj_0)
          ! K*c*d(adjc) ! Li
    !      CALL INFLUX_tracerAdj(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
    ! & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
    ! & Ntotal,Adj_0,Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,
    ! & unconfined,C)
          ! d(K*adjc*dc), x direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q1,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! d(K*adjc*dc), y direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q2,
     & Pvec,Q,Qvec,Q1_tmp3,Q2_tmp3,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          do j=1,nnode
              B(j)=B(j)-(Q1_tmp2(j)+Q2_tmp3(j))*144 ! Zhu
              !B(j)=B(j)+(Q1_tmp2(j)+Q2_tmp3(j))*144 ! Li
          enddo
          
          ! d(K*adjc*dc) ! Zhu
    !      if(ModDims23==2)
    ! & CALL MATRIX_f2(Cang,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
    ! &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
    ! &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined,
    ! & Adj_0,c)
          ! d(K*c*d(adjc)) ! Li
    !      if(ModDims23==2)
    ! & CALL MATRIX_f2(Cang,tdt,b,Its,Kfltyp,Kode,Kstdy,Lump,
    ! &                  Mband,NCONCT,Nelem,Nnode,Nodmat,Ntotal,Nvar,p
    ! &                  ,P1,Q,Sang,X,Y,time,lochdata,unconfined,
    ! & c,Adj_0)
          
          ! Does dc/dh=0?
          !B(lochdata)=B(lochdata)+1/tdt*144
          
          ! k*Dlong/theta*dc
          CALL INFLUX_tracerAdj2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,
     & Kfltyp,Kode,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,
     & Ntotal,C,Pvec,Q,Qvec,Q1,Q2,Rvec,Sang,Svec,X,Xvec,Y,
     & unconfined,Te)
          ! d(adjc)
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,adj_0,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! k*Dlong/theta*dc*d(adjc)
          do j=1,nnode
              Q1(j)=Q1(j)*Q1_tmp2(j) ! x direction
              Q2(j)=Q2(j)*Q2_tmp2(j) ! y direction
          enddo
          ! d(k*Dlong/theta*dc*d(adjc)), x direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q1,
     & Pvec,Q,Qvec,Q1_tmp2,Q2_tmp2,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          ! d(k*Dlong/theta*dc*d(adjc)), y direction
          CALL INFLUX2(Angnrm,Aq,Bq1,Bq2,Cang,Decomp,Epsv,Kfltyp,Kode,
     & Locate,Mband,Nconct,Ndiag,Nelem,Nnode,Nodmat,Ntotal,Q2,
     & Pvec,Q,Qvec,Q1_tmp3,Q2_tmp3,Rvec,Sang,Svec,X,Xvec,Y,printmessage,
     & unconfined)
          do j=1,nnode
              B(j)=B(j)+(Q1_tmp2(j)+Q2_tmp3(j))*144 ! Zhu
              !B(j)=B(j)-(Q1_tmp2(j)+Q2_tmp3(j))*144 ! Li
          enddo
          
      endif
              
      if(ModDims23==3) 
     & call adjointTracerSource(nelem,nnode,nodmat,C,Adj_0,B,x,y,z)
      
		!call SPeCIFY_O(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
          call SPeCIFY(A,B,its,KODE,MBAND,NDIAG,NNODE,NTOTAL,P1)
      
      ! Shallow Water Equation
      do j=1,nnriver
          call ShallowWater2(A,B,Nconct,Ntotal,Mband,Nnode,Its,
     & P,p1,p1,kstdy,dt,x,y,z,kode,ModDims23,
     & river(:,j),nriver(j),river_ic(:,j),S0(:,j),C0(:,j),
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
        endif
               !if(iout.ge.3)then
               !   write(39,*) la
               !   do j=1,nnode
               !      write(39,*) j,adj_f(j,la)
               !   enddo
               !endif
               
               if(dabs(toltime)<0.0001*dt) exit
            la=la+1
            toltime=toltime-tdt
            if(toltime<0.0001*tdt) toltime=0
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
         !!! Turn on after modify the integration !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,pms,ppp,adj_f,adji,
     * dt_adj,dtmul,dtmax)
          !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,cms,ccc,adj_c,adjic,
     * dt_adj,dtmul,dtmax)
         !!! Turn on after modify the integration !&&
          
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          do k=1,maxnhwdaet
          	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          enddo
          do j=1,nnode
              !p(j)=pms(j,k)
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
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcf(i,nelem,nnode,nhwdata,samptime,nts,nus,dt,
    ! *              	nodmat,x,y,z,pms,pmsic,adj_f(:,0:samptime),nqs,
    ! *                    adj_c(:,0:samptime),Jcf(:,i),cms,KPROB,fflag)
			if(ModDims23==2) 
     & call SensiJfc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic)
    !          if(ModDims23==3) 
    ! & 
              endif
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
!	    if (tsflag==1) then
!            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
!            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
!     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
!          endif
          else
          if(tsflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcTheta(i,nelem,nnode,nhwdata,samptime,nts,nus,
    ! *                 	  dt,nodmat,x,y,z,adj_c(:,0:samptime),
    ! *                      Jcw(:,i),cms,cmic,ThetaFlag,
    ! *					   q1s,q2s,q3s,nqs)	
              endif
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
      
      endsubroutine
      
!*******************************************************************
!*****add source terms for head adjoint equation for concentration measurements
	subroutine adjointTracerSource2D(nelem,nnode,nodmat,meanC,
     *         	AdjointFirst,CR,x,y,z)
	use material
	implicit none
	!dummy variables
	integer nelem,nnode
	integer nodmat(nelem,9)
	real*8  meanC(nnode),AdjointFirst(nnode),x(nnode),y(nnode),z(nnode)
	real*8 CR(nnode)

	!local variables
	integer j,nus,nods,k
	real*8 pg(8),f1(8)
	real*8 W1,W2,W3,term
	integer NG(8)
	real*8 Adjoint_source_1
	real*8 Adjoint_source_2
	real*8 Adjoint_source_3
	real*8 Adjoint_source_4
	real*8 Adjoint_source_5
	real*8 Adjoint_source_6
	real*8 Adjoint_source_7
	real*8 Adjoint_source_8

	do j=1,NELEM
			nus = 4
			do k=1,2
				nods=nodmat(j,k)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo !k
			do k=3,3
				nods=nodmat(j,2)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=4,4
				nods=nodmat(j,1)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=5,5
				nods=nodmat(j,4)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=6,6
				nods=nodmat(j,3)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=7,7
				nods=nodmat(j,3)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=8,8
				nods=nodmat(j,4)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
	        W1=X(NG(2))-X(NG(1))
			W2=Y(NG(5))-Y(NG(1))
			!W3=Z(NG(4))-Z(NG(1))
			W3=1
              !term=xk(avghead,j,1)
              term=satK(1,j)*144 ! 144/4
              !term=satK(1,j)*36 ! 144/4
              !term=satK(1,j)*18 ! 144/8
              
			!nods=nodmat(j,9)
			nods=j
			CR(NG(1))=CR(NG(1))-
     *			term*Adjoint_source_1(w1,w2,w3,pg,f1)
			CR(NG(2))=CR(NG(2))-
     *			term*Adjoint_source_2(w1,w2,w3,pg,f1)
			CR(NG(3))=CR(NG(3))-
     *			term*Adjoint_source_3(w1,w2,w3,pg,f1)
			CR(NG(4))=CR(NG(4))-
     *			term*Adjoint_source_4(w1,w2,w3,pg,f1)
			CR(NG(5))=CR(NG(5))-
     *			term*Adjoint_source_5(w1,w2,w3,pg,f1)
			CR(NG(6))=CR(NG(6))-
     *			term*Adjoint_source_6(w1,w2,w3,pg,f1)
			CR(NG(7))=CR(NG(7))-
     *			term*Adjoint_source_7(w1,w2,w3,pg,f1)
			CR(NG(8))=CR(NG(8))-
     *			term*Adjoint_source_8(w1,w2,w3,pg,f1)

	enddo !j	
	return
	end
	subroutine adjointTracerSource2D2(nelem,nnode,nodmat,meanC,
     *         	AdjointFirst,CR,x,y,z)
	use material
	implicit none
	!dummy variables
	integer nelem,nnode
	integer nodmat(nelem,9)
	real*8  meanC(nnode),AdjointFirst(nnode),x(nnode),y(nnode),z(nnode)
	real*8 CR(nnode)

	!local variables
	integer j,nus,nods,k
	real*8 pg(8),f1(8)
	real*8 W1,W2,W3,term
	integer NG(8)
	real*8 Adjoint_source_1
	real*8 Adjoint_source_2
	real*8 Adjoint_source_3
	real*8 Adjoint_source_4
	real*8 Adjoint_source_5
	real*8 Adjoint_source_6
	real*8 Adjoint_source_7
	real*8 Adjoint_source_8

	do j=1,NELEM
			nus = 4
			do k=1,2
				nods=nodmat(j,k)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo !k
			do k=3,3
				nods=nodmat(j,2)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=4,4
				nods=nodmat(j,1)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=5,5
				nods=nodmat(j,4)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=6,6
				nods=nodmat(j,3)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=7,7
				nods=nodmat(j,3)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
			do k=8,8
				nods=nodmat(j,4)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo
	        W1=X(NG(2))-X(NG(1))
			W2=Y(NG(5))-Y(NG(1))
			!W3=Z(NG(4))-Z(NG(1))
			W3=1
              !term=xk(avghead,j,1)
              term=satK(1,j)*18 ! 144/8
              
			!nods=nodmat(j,9)
			nods=j
			CR(NG(1))=CR(NG(1))+
     *			term*Adjoint_source_1(w1,w2,w3,pg,f1)
			CR(NG(2))=CR(NG(2))+
     *			term*Adjoint_source_2(w1,w2,w3,pg,f1)
			CR(NG(3))=CR(NG(3))+
     *			term*Adjoint_source_3(w1,w2,w3,pg,f1)
			CR(NG(4))=CR(NG(4))+
     *			term*Adjoint_source_4(w1,w2,w3,pg,f1)
			CR(NG(5))=CR(NG(5))+
     *			term*Adjoint_source_5(w1,w2,w3,pg,f1)
			CR(NG(6))=CR(NG(6))+
     *			term*Adjoint_source_6(w1,w2,w3,pg,f1)
			CR(NG(7))=CR(NG(7))+
     *			term*Adjoint_source_7(w1,w2,w3,pg,f1)
			CR(NG(8))=CR(NG(8))+
     *			term*Adjoint_source_8(w1,w2,w3,pg,f1)

	enddo !j	
	return
	end
	subroutine adjointTracerSource(nelem,nnode,nodmat,meanC,
     *         	AdjointFirst,CR,x,y,z)
	use material
	implicit none
	!dummy variables
	integer nelem,nnode
	integer nodmat(nelem,9)
	real*8  meanC(nnode),AdjointFirst(nnode),x(nnode),y(nnode),z(nnode)
	real*8 CR(nnode)

	!local variables
	integer j,nus,nods,k
	real*8 pg(8),f1(8)
	real*8 W1,W2,W3
	integer NG(8)
	real*8 Adjoint_source_1
	real*8 Adjoint_source_2
	real*8 Adjoint_source_3
	real*8 Adjoint_source_4
	real*8 Adjoint_source_5
	real*8 Adjoint_source_6
	real*8 Adjoint_source_7
	real*8 Adjoint_source_8

	do j=1,NELEM
			nus = 8
			if (NODMAT(J,7).eq.0) NUS = 6
			do k=1,nus
				nods=nodmat(j,k)
				pg(k)=meanC(nods)        ! c
				F1(k)=adjointFirst(nods) !adjc
				NG(k)=nods
			enddo !k
	        W1=X(NG(2))-X(NG(1))
			W2=Y(NG(5))-Y(NG(1))
			W3=Z(NG(4))-Z(NG(1))
              
			!nods=nodmat(j,9)
			nods=j
			CR(NG(1))=CR(NG(1))-
     *			satK(1,nods)*Adjoint_source_1(w1,w2,w3,pg,f1)
			CR(NG(2))=CR(NG(2))-
     *			satK(1,nods)*Adjoint_source_2(w1,w2,w3,pg,f1)
			CR(NG(3))=CR(NG(3))-
     *			satK(1,nods)*Adjoint_source_3(w1,w2,w3,pg,f1)
			CR(NG(4))=CR(NG(4))-
     *			satK(1,nods)*Adjoint_source_4(w1,w2,w3,pg,f1)
			CR(NG(5))=CR(NG(5))-
     *			satK(1,nods)*Adjoint_source_5(w1,w2,w3,pg,f1)
			CR(NG(6))=CR(NG(6))-
     *			satK(1,nods)*Adjoint_source_6(w1,w2,w3,pg,f1)
			CR(NG(7))=CR(NG(7))-
     *			satK(1,nods)*Adjoint_source_7(w1,w2,w3,pg,f1)
			CR(NG(8))=CR(NG(8))-
     *			satK(1,nods)*Adjoint_source_8(w1,w2,w3,pg,f1)

	enddo !j	
	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 1
	real*8 Function  Adjoint_source_1(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_1=
     -  (C1*F1*w1*w2)/(32.*w3) + (C2*F1*w1*w2)/(96.*w3) - 
     -  (C3*F1*w1*w2)/(96.*w3) - (C4*F1*w1*w2)/(32.*w3) + 
     -  (C5*F1*w1*w2)/(96.*w3) + (C6*F1*w1*w2)/(288.*w3) - 
     -  (C7*F1*w1*w2)/(288.*w3) - (C8*F1*w1*w2)/(96.*w3) + 
     -  (C1*F2*w1*w2)/(96.*w3) + (C2*F2*w1*w2)/(96.*w3) - 
     -  (C3*F2*w1*w2)/(96.*w3) - (C4*F2*w1*w2)/(96.*w3) + 
     -  (C5*F2*w1*w2)/(288.*w3) + (C6*F2*w1*w2)/(288.*w3) - 
     -  (C7*F2*w1*w2)/(288.*w3) - (C8*F2*w1*w2)/(288.*w3) + 
     -  (C1*F3*w1*w2)/(96.*w3) + (C2*F3*w1*w2)/(96.*w3) - 
     -  (C3*F3*w1*w2)/(96.*w3) - (C4*F3*w1*w2)/(96.*w3) + 
     -  (C5*F3*w1*w2)/(288.*w3) + (C6*F3*w1*w2)/(288.*w3) - 
     -  (C7*F3*w1*w2)/(288.*w3) - (C8*F3*w1*w2)/(288.*w3) + 
     -  (C1*F4*w1*w2)/(32.*w3) + (C2*F4*w1*w2)/(96.*w3) - 
     -  (C3*F4*w1*w2)/(96.*w3) - (C4*F4*w1*w2)/(32.*w3) + 
     -  (C5*F4*w1*w2)/(96.*w3) + (C6*F4*w1*w2)/(288.*w3) - 
     -  (C7*F4*w1*w2)/(288.*w3) - (C8*F4*w1*w2)/(96.*w3) + 
     -  (C1*F5*w1*w2)/(96.*w3) + (C2*F5*w1*w2)/(288.*w3) - 
     -  (C3*F5*w1*w2)/(288.*w3) - (C4*F5*w1*w2)/(96.*w3) + 
     -  (C5*F5*w1*w2)/(96.*w3) + (C6*F5*w1*w2)/(288.*w3) - 
     -  (C7*F5*w1*w2)/(288.*w3) - (C8*F5*w1*w2)/(96.*w3) + 
     -  (C1*F6*w1*w2)/(288.*w3) + (C2*F6*w1*w2)/(288.*w3) - 
     -  (C3*F6*w1*w2)/(288.*w3) - (C4*F6*w1*w2)/(288.*w3) + 
     -  (C5*F6*w1*w2)/(288.*w3) + (C6*F6*w1*w2)/(288.*w3) - 
     -  (C7*F6*w1*w2)/(288.*w3) - (C8*F6*w1*w2)/(288.*w3) + 
     -  (C1*F7*w1*w2)/(96.*w3) + (C2*F7*w1*w2)/(288.*w3) - 
     -  (C3*F7*w1*w2)/(288.*w3) - (C4*F7*w1*w2)/(96.*w3) + 
     -  (C5*F7*w1*w2)/(96.*w3) + (C6*F7*w1*w2)/(288.*w3) - 
     -  (C7*F7*w1*w2)/(288.*w3) - (C8*F7*w1*w2)/(96.*w3) + 
     -  (C1*F8*w1*w2)/(96.*w3) + (C2*F8*w1*w2)/(288.*w3) - 
     -  (C3*F8*w1*w2)/(288.*w3) - (C4*F8*w1*w2)/(96.*w3) + 
     -  (C5*F8*w1*w2)/(96.*w3) + (C6*F8*w1*w2)/(288.*w3) - 
     -  (C7*F8*w1*w2)/(288.*w3) - (C8*F8*w1*w2)/(96.*w3) + 
     -  (C1*F1*w1*w3)/(32.*w2) + (C2*F1*w1*w3)/(96.*w2) + 
     -  (C3*F1*w1*w3)/(288.*w2) + (C4*F1*w1*w3)/(96.*w2) - 
     -  (C5*F1*w1*w3)/(32.*w2) - (C6*F1*w1*w3)/(96.*w2) - 
     -  (C7*F1*w1*w3)/(288.*w2) - (C8*F1*w1*w3)/(96.*w2) + 
     -  (C1*F2*w1*w3)/(96.*w2) + (C2*F2*w1*w3)/(96.*w2) + 
     -  (C3*F2*w1*w3)/(288.*w2) + (C4*F2*w1*w3)/(288.*w2) - 
     -  (C5*F2*w1*w3)/(96.*w2) - (C6*F2*w1*w3)/(96.*w2) - 
     -  (C7*F2*w1*w3)/(288.*w2) - (C8*F2*w1*w3)/(288.*w2) + 
     -  (C1*F3*w1*w3)/(288.*w2) + (C2*F3*w1*w3)/(288.*w2) + 
     -  (C3*F3*w1*w3)/(288.*w2) + (C4*F3*w1*w3)/(288.*w2) - 
     -  (C5*F3*w1*w3)/(288.*w2) - (C6*F3*w1*w3)/(288.*w2) - 
     -  (C7*F3*w1*w3)/(288.*w2) - (C8*F3*w1*w3)/(288.*w2) + 
     -  (C1*F4*w1*w3)/(96.*w2) + (C2*F4*w1*w3)/(288.*w2) + 
     -  (C3*F4*w1*w3)/(288.*w2) + (C4*F4*w1*w3)/(96.*w2) - 
     -  (C5*F4*w1*w3)/(96.*w2) - (C6*F4*w1*w3)/(288.*w2) - 
     -  (C7*F4*w1*w3)/(288.*w2) - (C8*F4*w1*w3)/(96.*w2) + 
     -  (C1*F5*w1*w3)/(32.*w2) + (C2*F5*w1*w3)/(96.*w2) + 
     -  (C3*F5*w1*w3)/(288.*w2) + (C4*F5*w1*w3)/(96.*w2) - 
     -  (C5*F5*w1*w3)/(32.*w2) - (C6*F5*w1*w3)/(96.*w2) - 
     -  (C7*F5*w1*w3)/(288.*w2) - (C8*F5*w1*w3)/(96.*w2) + 
     -  (C1*F6*w1*w3)/(96.*w2) + (C2*F6*w1*w3)/(96.*w2) + 
     -  (C3*F6*w1*w3)/(288.*w2) + (C4*F6*w1*w3)/(288.*w2) - 
     -  (C5*F6*w1*w3)/(96.*w2) - (C6*F6*w1*w3)/(96.*w2) - 
     -  (C7*F6*w1*w3)/(288.*w2) - (C8*F6*w1*w3)/(288.*w2) + 
     -  (C1*F7*w1*w3)/(96.*w2) + (C2*F7*w1*w3)/(288.*w2) + 
     -  (C3*F7*w1*w3)/(288.*w2) + (C4*F7*w1*w3)/(96.*w2) - 
     -  (C5*F7*w1*w3)/(96.*w2) - (C6*F7*w1*w3)/(288.*w2) - 
     -  (C7*F7*w1*w3)/(288.*w2) - (C8*F7*w1*w3)/(96.*w2) + 
     -  (C1*F8*w1*w3)/(96.*w2) + (C2*F8*w1*w3)/(288.*w2) + 
     -  (C3*F8*w1*w3)/(288.*w2) + (C4*F8*w1*w3)/(96.*w2) - 
     -  (C5*F8*w1*w3)/(96.*w2) - (C6*F8*w1*w3)/(288.*w2) - 
     -  (C7*F8*w1*w3)/(288.*w2) - (C8*F8*w1*w3)/(96.*w2) + 
     -  (C1*F1*w2*w3)/(32.*w1) - (C2*F1*w2*w3)/(32.*w1) - 
     -  (C3*F1*w2*w3)/(96.*w1) + (C4*F1*w2*w3)/(96.*w1) + 
     -  (C5*F1*w2*w3)/(96.*w1) - (C6*F1*w2*w3)/(96.*w1) - 
     -  (C7*F1*w2*w3)/(288.*w1) + (C8*F1*w2*w3)/(288.*w1) + 
     -  (C1*F2*w2*w3)/(32.*w1) - (C2*F2*w2*w3)/(32.*w1) - 
     -  (C3*F2*w2*w3)/(96.*w1) + (C4*F2*w2*w3)/(96.*w1) + 
     -  (C5*F2*w2*w3)/(96.*w1) - (C6*F2*w2*w3)/(96.*w1) - 
     -  (C7*F2*w2*w3)/(288.*w1) + (C8*F2*w2*w3)/(288.*w1) + 
     -  (C1*F3*w2*w3)/(96.*w1) - (C2*F3*w2*w3)/(96.*w1) - 
     -  (C3*F3*w2*w3)/(96.*w1) + (C4*F3*w2*w3)/(96.*w1) + 
     -  (C5*F3*w2*w3)/(288.*w1) - (C6*F3*w2*w3)/(288.*w1) - 
     -  (C7*F3*w2*w3)/(288.*w1) + (C8*F3*w2*w3)/(288.*w1) + 
     -  (C1*F4*w2*w3)/(96.*w1) - (C2*F4*w2*w3)/(96.*w1) - 
     -  (C3*F4*w2*w3)/(96.*w1) + (C4*F4*w2*w3)/(96.*w1) + 
     -  (C5*F4*w2*w3)/(288.*w1) - (C6*F4*w2*w3)/(288.*w1) - 
     -  (C7*F4*w2*w3)/(288.*w1) + (C8*F4*w2*w3)/(288.*w1) + 
     -  (C1*F5*w2*w3)/(96.*w1) - (C2*F5*w2*w3)/(96.*w1) - 
     -  (C3*F5*w2*w3)/(288.*w1) + (C4*F5*w2*w3)/(288.*w1) + 
     -  (C5*F5*w2*w3)/(96.*w1) - (C6*F5*w2*w3)/(96.*w1) - 
     -  (C7*F5*w2*w3)/(288.*w1) + (C8*F5*w2*w3)/(288.*w1) + 
     -  (C1*F6*w2*w3)/(96.*w1) - (C2*F6*w2*w3)/(96.*w1) - 
     -  (C3*F6*w2*w3)/(288.*w1) + (C4*F6*w2*w3)/(288.*w1) + 
     -  (C5*F6*w2*w3)/(96.*w1) - (C6*F6*w2*w3)/(96.*w1) - 
     -  (C7*F6*w2*w3)/(288.*w1) + (C8*F6*w2*w3)/(288.*w1) + 
     -  (C1*F7*w2*w3)/(288.*w1) - (C2*F7*w2*w3)/(288.*w1) - 
     -  (C3*F7*w2*w3)/(288.*w1) + (C4*F7*w2*w3)/(288.*w1) + 
     -  (C5*F7*w2*w3)/(288.*w1) - (C6*F7*w2*w3)/(288.*w1) - 
     -  (C7*F7*w2*w3)/(288.*w1) + (C8*F7*w2*w3)/(288.*w1) + 
     -  (C1*F8*w2*w3)/(288.*w1) - (C2*F8*w2*w3)/(288.*w1) - 
     -  (C3*F8*w2*w3)/(288.*w1) + (C4*F8*w2*w3)/(288.*w1) + 
     -  (C5*F8*w2*w3)/(288.*w1) - (C6*F8*w2*w3)/(288.*w1) - 
     -  (C7*F8*w2*w3)/(288.*w1) + (C8*F8*w2*w3)/(288.*w1)
	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 2
	real*8 Function  Adjoint_source_2(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_2=
     -   (C1*F1*w1*w2)/(96.*w3) + (C2*F1*w1*w2)/(96.*w3) - 
     -  (C3*F1*w1*w2)/(96.*w3) - (C4*F1*w1*w2)/(96.*w3) + 
     -  (C5*F1*w1*w2)/(288.*w3) + (C6*F1*w1*w2)/(288.*w3) - 
     -  (C7*F1*w1*w2)/(288.*w3) - (C8*F1*w1*w2)/(288.*w3) + 
     -  (C1*F2*w1*w2)/(96.*w3) + (C2*F2*w1*w2)/(32.*w3) - 
     -  (C3*F2*w1*w2)/(32.*w3) - (C4*F2*w1*w2)/(96.*w3) + 
     -  (C5*F2*w1*w2)/(288.*w3) + (C6*F2*w1*w2)/(96.*w3) - 
     -  (C7*F2*w1*w2)/(96.*w3) - (C8*F2*w1*w2)/(288.*w3) + 
     -  (C1*F3*w1*w2)/(96.*w3) + (C2*F3*w1*w2)/(32.*w3) - 
     -  (C3*F3*w1*w2)/(32.*w3) - (C4*F3*w1*w2)/(96.*w3) + 
     -  (C5*F3*w1*w2)/(288.*w3) + (C6*F3*w1*w2)/(96.*w3) - 
     -  (C7*F3*w1*w2)/(96.*w3) - (C8*F3*w1*w2)/(288.*w3) + 
     -  (C1*F4*w1*w2)/(96.*w3) + (C2*F4*w1*w2)/(96.*w3) - 
     -  (C3*F4*w1*w2)/(96.*w3) - (C4*F4*w1*w2)/(96.*w3) + 
     -  (C5*F4*w1*w2)/(288.*w3) + (C6*F4*w1*w2)/(288.*w3) - 
     -  (C7*F4*w1*w2)/(288.*w3) - (C8*F4*w1*w2)/(288.*w3) + 
     -  (C1*F5*w1*w2)/(288.*w3) + (C2*F5*w1*w2)/(288.*w3) - 
     -  (C3*F5*w1*w2)/(288.*w3) - (C4*F5*w1*w2)/(288.*w3) + 
     -  (C5*F5*w1*w2)/(288.*w3) + (C6*F5*w1*w2)/(288.*w3) - 
     -  (C7*F5*w1*w2)/(288.*w3) - (C8*F5*w1*w2)/(288.*w3) + 
     -  (C1*F6*w1*w2)/(288.*w3) + (C2*F6*w1*w2)/(96.*w3) - 
     -  (C3*F6*w1*w2)/(96.*w3) - (C4*F6*w1*w2)/(288.*w3) + 
     -  (C5*F6*w1*w2)/(288.*w3) + (C6*F6*w1*w2)/(96.*w3) - 
     -  (C7*F6*w1*w2)/(96.*w3) - (C8*F6*w1*w2)/(288.*w3) + 
     -  (C1*F7*w1*w2)/(288.*w3) + (C2*F7*w1*w2)/(288.*w3) - 
     -  (C3*F7*w1*w2)/(288.*w3) - (C4*F7*w1*w2)/(288.*w3) + 
     -  (C5*F7*w1*w2)/(288.*w3) + (C6*F7*w1*w2)/(288.*w3) - 
     -  (C7*F7*w1*w2)/(288.*w3) - (C8*F7*w1*w2)/(288.*w3) + 
     -  (C1*F8*w1*w2)/(288.*w3) + (C2*F8*w1*w2)/(288.*w3) - 
     -  (C3*F8*w1*w2)/(288.*w3) - (C4*F8*w1*w2)/(288.*w3) + 
     -  (C5*F8*w1*w2)/(288.*w3) + (C6*F8*w1*w2)/(288.*w3) - 
     -  (C7*F8*w1*w2)/(288.*w3) - (C8*F8*w1*w2)/(288.*w3) + 
     -  (C1*F1*w1*w3)/(96.*w2) + (C2*F1*w1*w3)/(96.*w2) + 
     -  (C3*F1*w1*w3)/(288.*w2) + (C4*F1*w1*w3)/(288.*w2) - 
     -  (C5*F1*w1*w3)/(96.*w2) - (C6*F1*w1*w3)/(96.*w2) - 
     -  (C7*F1*w1*w3)/(288.*w2) - (C8*F1*w1*w3)/(288.*w2) + 
     -  (C1*F2*w1*w3)/(96.*w2) + (C2*F2*w1*w3)/(32.*w2) + 
     -  (C3*F2*w1*w3)/(96.*w2) + (C4*F2*w1*w3)/(288.*w2) - 
     -  (C5*F2*w1*w3)/(96.*w2) - (C6*F2*w1*w3)/(32.*w2) - 
     -  (C7*F2*w1*w3)/(96.*w2) - (C8*F2*w1*w3)/(288.*w2) + 
     -  (C1*F3*w1*w3)/(288.*w2) + (C2*F3*w1*w3)/(96.*w2) + 
     -  (C3*F3*w1*w3)/(96.*w2) + (C4*F3*w1*w3)/(288.*w2) - 
     -  (C5*F3*w1*w3)/(288.*w2) - (C6*F3*w1*w3)/(96.*w2) - 
     -  (C7*F3*w1*w3)/(96.*w2) - (C8*F3*w1*w3)/(288.*w2) + 
     -  (C1*F4*w1*w3)/(288.*w2) + (C2*F4*w1*w3)/(288.*w2) + 
     -  (C3*F4*w1*w3)/(288.*w2) + (C4*F4*w1*w3)/(288.*w2) - 
     -  (C5*F4*w1*w3)/(288.*w2) - (C6*F4*w1*w3)/(288.*w2) - 
     -  (C7*F4*w1*w3)/(288.*w2) - (C8*F4*w1*w3)/(288.*w2) + 
     -  (C1*F5*w1*w3)/(96.*w2) + (C2*F5*w1*w3)/(96.*w2) + 
     -  (C3*F5*w1*w3)/(288.*w2) + (C4*F5*w1*w3)/(288.*w2) - 
     -  (C5*F5*w1*w3)/(96.*w2) - (C6*F5*w1*w3)/(96.*w2) - 
     -  (C7*F5*w1*w3)/(288.*w2) - (C8*F5*w1*w3)/(288.*w2) + 
     -  (C1*F6*w1*w3)/(96.*w2) + (C2*F6*w1*w3)/(32.*w2) + 
     -  (C3*F6*w1*w3)/(96.*w2) + (C4*F6*w1*w3)/(288.*w2) - 
     -  (C5*F6*w1*w3)/(96.*w2) - (C6*F6*w1*w3)/(32.*w2) - 
     -  (C7*F6*w1*w3)/(96.*w2) - (C8*F6*w1*w3)/(288.*w2) + 
     -  (C1*F7*w1*w3)/(288.*w2) + (C2*F7*w1*w3)/(288.*w2) + 
     -  (C3*F7*w1*w3)/(288.*w2) + (C4*F7*w1*w3)/(288.*w2) - 
     -  (C5*F7*w1*w3)/(288.*w2) - (C6*F7*w1*w3)/(288.*w2) - 
     -  (C7*F7*w1*w3)/(288.*w2) - (C8*F7*w1*w3)/(288.*w2) + 
     -  (C1*F8*w1*w3)/(288.*w2) + (C2*F8*w1*w3)/(288.*w2) + 
     -  (C3*F8*w1*w3)/(288.*w2) + (C4*F8*w1*w3)/(288.*w2) - 
     -  (C5*F8*w1*w3)/(288.*w2) - (C6*F8*w1*w3)/(288.*w2) - 
     -  (C7*F8*w1*w3)/(288.*w2) - (C8*F8*w1*w3)/(288.*w2) - 
     -  (C1*F1*w2*w3)/(32.*w1) + (C2*F1*w2*w3)/(32.*w1) + 
     -  (C3*F1*w2*w3)/(96.*w1) - (C4*F1*w2*w3)/(96.*w1) - 
     -  (C5*F1*w2*w3)/(96.*w1) + (C6*F1*w2*w3)/(96.*w1) + 
     -  (C7*F1*w2*w3)/(288.*w1) - (C8*F1*w2*w3)/(288.*w1) - 
     -  (C1*F2*w2*w3)/(32.*w1) + (C2*F2*w2*w3)/(32.*w1) + 
     -  (C3*F2*w2*w3)/(96.*w1) - (C4*F2*w2*w3)/(96.*w1) - 
     -  (C5*F2*w2*w3)/(96.*w1) + (C6*F2*w2*w3)/(96.*w1) + 
     -  (C7*F2*w2*w3)/(288.*w1) - (C8*F2*w2*w3)/(288.*w1) - 
     -  (C1*F3*w2*w3)/(96.*w1) + (C2*F3*w2*w3)/(96.*w1) + 
     -  (C3*F3*w2*w3)/(96.*w1) - (C4*F3*w2*w3)/(96.*w1) - 
     -  (C5*F3*w2*w3)/(288.*w1) + (C6*F3*w2*w3)/(288.*w1) + 
     -  (C7*F3*w2*w3)/(288.*w1) - (C8*F3*w2*w3)/(288.*w1) - 
     -  (C1*F4*w2*w3)/(96.*w1) + (C2*F4*w2*w3)/(96.*w1) + 
     -  (C3*F4*w2*w3)/(96.*w1) - (C4*F4*w2*w3)/(96.*w1) - 
     -  (C5*F4*w2*w3)/(288.*w1) + (C6*F4*w2*w3)/(288.*w1) + 
     -  (C7*F4*w2*w3)/(288.*w1) - (C8*F4*w2*w3)/(288.*w1) - 
     -  (C1*F5*w2*w3)/(96.*w1) + (C2*F5*w2*w3)/(96.*w1) + 
     -  (C3*F5*w2*w3)/(288.*w1) - (C4*F5*w2*w3)/(288.*w1) - 
     -  (C5*F5*w2*w3)/(96.*w1) + (C6*F5*w2*w3)/(96.*w1) + 
     -  (C7*F5*w2*w3)/(288.*w1) - (C8*F5*w2*w3)/(288.*w1) - 
     -  (C1*F6*w2*w3)/(96.*w1) + (C2*F6*w2*w3)/(96.*w1) + 
     -  (C3*F6*w2*w3)/(288.*w1) - (C4*F6*w2*w3)/(288.*w1) - 
     -  (C5*F6*w2*w3)/(96.*w1) + (C6*F6*w2*w3)/(96.*w1) + 
     -  (C7*F6*w2*w3)/(288.*w1) - (C8*F6*w2*w3)/(288.*w1) - 
     -  (C1*F7*w2*w3)/(288.*w1) + (C2*F7*w2*w3)/(288.*w1) + 
     -  (C3*F7*w2*w3)/(288.*w1) - (C4*F7*w2*w3)/(288.*w1) - 
     -  (C5*F7*w2*w3)/(288.*w1) + (C6*F7*w2*w3)/(288.*w1) + 
     -  (C7*F7*w2*w3)/(288.*w1) - (C8*F7*w2*w3)/(288.*w1) - 
     -  (C1*F8*w2*w3)/(288.*w1) + (C2*F8*w2*w3)/(288.*w1) + 
     -  (C3*F8*w2*w3)/(288.*w1) - (C4*F8*w2*w3)/(288.*w1) - 
     -  (C5*F8*w2*w3)/(288.*w1) + (C6*F8*w2*w3)/(288.*w1) + 
     -  (C7*F8*w2*w3)/(288.*w1) - (C8*F8*w2*w3)/(288.*w1)
     
     	return
	end

****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 3
	real*8 Function  Adjoint_source_3(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_3=
     -   -(C1*F1*w1*w2)/(96.*w3) - (C2*F1*w1*w2)/(96.*w3) + 
     -  (C3*F1*w1*w2)/(96.*w3) + (C4*F1*w1*w2)/(96.*w3) - 
     -  (C5*F1*w1*w2)/(288.*w3) - (C6*F1*w1*w2)/(288.*w3) + 
     -  (C7*F1*w1*w2)/(288.*w3) + (C8*F1*w1*w2)/(288.*w3) - 
     -  (C1*F2*w1*w2)/(96.*w3) - (C2*F2*w1*w2)/(32.*w3) + 
     -  (C3*F2*w1*w2)/(32.*w3) + (C4*F2*w1*w2)/(96.*w3) - 
     -  (C5*F2*w1*w2)/(288.*w3) - (C6*F2*w1*w2)/(96.*w3) + 
     -  (C7*F2*w1*w2)/(96.*w3) + (C8*F2*w1*w2)/(288.*w3) - 
     -  (C1*F3*w1*w2)/(96.*w3) - (C2*F3*w1*w2)/(32.*w3) + 
     -  (C3*F3*w1*w2)/(32.*w3) + (C4*F3*w1*w2)/(96.*w3) - 
     -  (C5*F3*w1*w2)/(288.*w3) - (C6*F3*w1*w2)/(96.*w3) + 
     -  (C7*F3*w1*w2)/(96.*w3) + (C8*F3*w1*w2)/(288.*w3) - 
     -  (C1*F4*w1*w2)/(96.*w3) - (C2*F4*w1*w2)/(96.*w3) + 
     -  (C3*F4*w1*w2)/(96.*w3) + (C4*F4*w1*w2)/(96.*w3) - 
     -  (C5*F4*w1*w2)/(288.*w3) - (C6*F4*w1*w2)/(288.*w3) + 
     -  (C7*F4*w1*w2)/(288.*w3) + (C8*F4*w1*w2)/(288.*w3) - 
     -  (C1*F5*w1*w2)/(288.*w3) - (C2*F5*w1*w2)/(288.*w3) + 
     -  (C3*F5*w1*w2)/(288.*w3) + (C4*F5*w1*w2)/(288.*w3) - 
     -  (C5*F5*w1*w2)/(288.*w3) - (C6*F5*w1*w2)/(288.*w3) + 
     -  (C7*F5*w1*w2)/(288.*w3) + (C8*F5*w1*w2)/(288.*w3) - 
     -  (C1*F6*w1*w2)/(288.*w3) - (C2*F6*w1*w2)/(96.*w3) + 
     -  (C3*F6*w1*w2)/(96.*w3) + (C4*F6*w1*w2)/(288.*w3) - 
     -  (C5*F6*w1*w2)/(288.*w3) - (C6*F6*w1*w2)/(96.*w3) + 
     -  (C7*F6*w1*w2)/(96.*w3) + (C8*F6*w1*w2)/(288.*w3) - 
     -  (C1*F7*w1*w2)/(288.*w3) - (C2*F7*w1*w2)/(288.*w3) + 
     -  (C3*F7*w1*w2)/(288.*w3) + (C4*F7*w1*w2)/(288.*w3) - 
     -  (C5*F7*w1*w2)/(288.*w3) - (C6*F7*w1*w2)/(288.*w3) + 
     -  (C7*F7*w1*w2)/(288.*w3) + (C8*F7*w1*w2)/(288.*w3) - 
     -  (C1*F8*w1*w2)/(288.*w3) - (C2*F8*w1*w2)/(288.*w3) + 
     -  (C3*F8*w1*w2)/(288.*w3) + (C4*F8*w1*w2)/(288.*w3) - 
     -  (C5*F8*w1*w2)/(288.*w3) - (C6*F8*w1*w2)/(288.*w3) + 
     -  (C7*F8*w1*w2)/(288.*w3) + (C8*F8*w1*w2)/(288.*w3) + 
     -  (C1*F1*w1*w3)/(288.*w2) + (C2*F1*w1*w3)/(288.*w2) + 
     -  (C3*F1*w1*w3)/(288.*w2) + (C4*F1*w1*w3)/(288.*w2) - 
     -  (C5*F1*w1*w3)/(288.*w2) - (C6*F1*w1*w3)/(288.*w2) - 
     -  (C7*F1*w1*w3)/(288.*w2) - (C8*F1*w1*w3)/(288.*w2) + 
     -  (C1*F2*w1*w3)/(288.*w2) + (C2*F2*w1*w3)/(96.*w2) + 
     -  (C3*F2*w1*w3)/(96.*w2) + (C4*F2*w1*w3)/(288.*w2) - 
     -  (C5*F2*w1*w3)/(288.*w2) - (C6*F2*w1*w3)/(96.*w2) - 
     -  (C7*F2*w1*w3)/(96.*w2) - (C8*F2*w1*w3)/(288.*w2) + 
     -  (C1*F3*w1*w3)/(288.*w2) + (C2*F3*w1*w3)/(96.*w2) + 
     -  (C3*F3*w1*w3)/(32.*w2) + (C4*F3*w1*w3)/(96.*w2) - 
     -  (C5*F3*w1*w3)/(288.*w2) - (C6*F3*w1*w3)/(96.*w2) - 
     -  (C7*F3*w1*w3)/(32.*w2) - (C8*F3*w1*w3)/(96.*w2) + 
     -  (C1*F4*w1*w3)/(288.*w2) + (C2*F4*w1*w3)/(288.*w2) + 
     -  (C3*F4*w1*w3)/(96.*w2) + (C4*F4*w1*w3)/(96.*w2) - 
     -  (C5*F4*w1*w3)/(288.*w2) - (C6*F4*w1*w3)/(288.*w2) - 
     -  (C7*F4*w1*w3)/(96.*w2) - (C8*F4*w1*w3)/(96.*w2) + 
     -  (C1*F5*w1*w3)/(288.*w2) + (C2*F5*w1*w3)/(288.*w2) + 
     -  (C3*F5*w1*w3)/(288.*w2) + (C4*F5*w1*w3)/(288.*w2) - 
     -  (C5*F5*w1*w3)/(288.*w2) - (C6*F5*w1*w3)/(288.*w2) - 
     -  (C7*F5*w1*w3)/(288.*w2) - (C8*F5*w1*w3)/(288.*w2) + 
     -  (C1*F6*w1*w3)/(288.*w2) + (C2*F6*w1*w3)/(96.*w2) + 
     -  (C3*F6*w1*w3)/(96.*w2) + (C4*F6*w1*w3)/(288.*w2) - 
     -  (C5*F6*w1*w3)/(288.*w2) - (C6*F6*w1*w3)/(96.*w2) - 
     -  (C7*F6*w1*w3)/(96.*w2) - (C8*F6*w1*w3)/(288.*w2) + 
     -  (C1*F7*w1*w3)/(288.*w2) + (C2*F7*w1*w3)/(288.*w2) + 
     -  (C3*F7*w1*w3)/(96.*w2) + (C4*F7*w1*w3)/(96.*w2) - 
     -  (C5*F7*w1*w3)/(288.*w2) - (C6*F7*w1*w3)/(288.*w2) - 
     -  (C7*F7*w1*w3)/(96.*w2) - (C8*F7*w1*w3)/(96.*w2) + 
     -  (C1*F8*w1*w3)/(288.*w2) + (C2*F8*w1*w3)/(288.*w2) + 
     -  (C3*F8*w1*w3)/(96.*w2) + (C4*F8*w1*w3)/(96.*w2) - 
     -  (C5*F8*w1*w3)/(288.*w2) - (C6*F8*w1*w3)/(288.*w2) - 
     -  (C7*F8*w1*w3)/(96.*w2) - (C8*F8*w1*w3)/(96.*w2) - 
     -  (C1*F1*w2*w3)/(96.*w1) + (C2*F1*w2*w3)/(96.*w1) + 
     -  (C3*F1*w2*w3)/(96.*w1) - (C4*F1*w2*w3)/(96.*w1) - 
     -  (C5*F1*w2*w3)/(288.*w1) + (C6*F1*w2*w3)/(288.*w1) + 
     -  (C7*F1*w2*w3)/(288.*w1) - (C8*F1*w2*w3)/(288.*w1) - 
     -  (C1*F2*w2*w3)/(96.*w1) + (C2*F2*w2*w3)/(96.*w1) + 
     -  (C3*F2*w2*w3)/(96.*w1) - (C4*F2*w2*w3)/(96.*w1) - 
     -  (C5*F2*w2*w3)/(288.*w1) + (C6*F2*w2*w3)/(288.*w1) + 
     -  (C7*F2*w2*w3)/(288.*w1) - (C8*F2*w2*w3)/(288.*w1) - 
     -  (C1*F3*w2*w3)/(96.*w1) + (C2*F3*w2*w3)/(96.*w1) + 
     -  (C3*F3*w2*w3)/(32.*w1) - (C4*F3*w2*w3)/(32.*w1) - 
     -  (C5*F3*w2*w3)/(288.*w1) + (C6*F3*w2*w3)/(288.*w1) + 
     -  (C7*F3*w2*w3)/(96.*w1) - (C8*F3*w2*w3)/(96.*w1) - 
     -  (C1*F4*w2*w3)/(96.*w1) + (C2*F4*w2*w3)/(96.*w1) + 
     -  (C3*F4*w2*w3)/(32.*w1) - (C4*F4*w2*w3)/(32.*w1) - 
     -  (C5*F4*w2*w3)/(288.*w1) + (C6*F4*w2*w3)/(288.*w1) + 
     -  (C7*F4*w2*w3)/(96.*w1) - (C8*F4*w2*w3)/(96.*w1) - 
     -  (C1*F5*w2*w3)/(288.*w1) + (C2*F5*w2*w3)/(288.*w1) + 
     -  (C3*F5*w2*w3)/(288.*w1) - (C4*F5*w2*w3)/(288.*w1) - 
     -  (C5*F5*w2*w3)/(288.*w1) + (C6*F5*w2*w3)/(288.*w1) + 
     -  (C7*F5*w2*w3)/(288.*w1) - (C8*F5*w2*w3)/(288.*w1) - 
     -  (C1*F6*w2*w3)/(288.*w1) + (C2*F6*w2*w3)/(288.*w1) + 
     -  (C3*F6*w2*w3)/(288.*w1) - (C4*F6*w2*w3)/(288.*w1) - 
     -  (C5*F6*w2*w3)/(288.*w1) + (C6*F6*w2*w3)/(288.*w1) + 
     -  (C7*F6*w2*w3)/(288.*w1) - (C8*F6*w2*w3)/(288.*w1) - 
     -  (C1*F7*w2*w3)/(288.*w1) + (C2*F7*w2*w3)/(288.*w1) + 
     -  (C3*F7*w2*w3)/(96.*w1) - (C4*F7*w2*w3)/(96.*w1) - 
     -  (C5*F7*w2*w3)/(288.*w1) + (C6*F7*w2*w3)/(288.*w1) + 
     -  (C7*F7*w2*w3)/(96.*w1) - (C8*F7*w2*w3)/(96.*w1) - 
     -  (C1*F8*w2*w3)/(288.*w1) + (C2*F8*w2*w3)/(288.*w1) + 
     -  (C3*F8*w2*w3)/(96.*w1) - (C4*F8*w2*w3)/(96.*w1) - 
     -  (C5*F8*w2*w3)/(288.*w1) + (C6*F8*w2*w3)/(288.*w1) + 
     -  (C7*F8*w2*w3)/(96.*w1) - (C8*F8*w2*w3)/(96.*w1)     

     	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 4
	real*8 Function  Adjoint_source_4(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_4=
     -   -(C1*F1*w1*w2)/(32.*w3) - (C2*F1*w1*w2)/(96.*w3) + 
     -  (C3*F1*w1*w2)/(96.*w3) + (C4*F1*w1*w2)/(32.*w3) - 
     -  (C5*F1*w1*w2)/(96.*w3) - (C6*F1*w1*w2)/(288.*w3) + 
     -  (C7*F1*w1*w2)/(288.*w3) + (C8*F1*w1*w2)/(96.*w3) - 
     -  (C1*F2*w1*w2)/(96.*w3) - (C2*F2*w1*w2)/(96.*w3) + 
     -  (C3*F2*w1*w2)/(96.*w3) + (C4*F2*w1*w2)/(96.*w3) - 
     -  (C5*F2*w1*w2)/(288.*w3) - (C6*F2*w1*w2)/(288.*w3) + 
     -  (C7*F2*w1*w2)/(288.*w3) + (C8*F2*w1*w2)/(288.*w3) - 
     -  (C1*F3*w1*w2)/(96.*w3) - (C2*F3*w1*w2)/(96.*w3) + 
     -  (C3*F3*w1*w2)/(96.*w3) + (C4*F3*w1*w2)/(96.*w3) - 
     -  (C5*F3*w1*w2)/(288.*w3) - (C6*F3*w1*w2)/(288.*w3) + 
     -  (C7*F3*w1*w2)/(288.*w3) + (C8*F3*w1*w2)/(288.*w3) - 
     -  (C1*F4*w1*w2)/(32.*w3) - (C2*F4*w1*w2)/(96.*w3) + 
     -  (C3*F4*w1*w2)/(96.*w3) + (C4*F4*w1*w2)/(32.*w3) - 
     -  (C5*F4*w1*w2)/(96.*w3) - (C6*F4*w1*w2)/(288.*w3) + 
     -  (C7*F4*w1*w2)/(288.*w3) + (C8*F4*w1*w2)/(96.*w3) - 
     -  (C1*F5*w1*w2)/(96.*w3) - (C2*F5*w1*w2)/(288.*w3) + 
     -  (C3*F5*w1*w2)/(288.*w3) + (C4*F5*w1*w2)/(96.*w3) - 
     -  (C5*F5*w1*w2)/(96.*w3) - (C6*F5*w1*w2)/(288.*w3) + 
     -  (C7*F5*w1*w2)/(288.*w3) + (C8*F5*w1*w2)/(96.*w3) - 
     -  (C1*F6*w1*w2)/(288.*w3) - (C2*F6*w1*w2)/(288.*w3) + 
     -  (C3*F6*w1*w2)/(288.*w3) + (C4*F6*w1*w2)/(288.*w3) - 
     -  (C5*F6*w1*w2)/(288.*w3) - (C6*F6*w1*w2)/(288.*w3) + 
     -  (C7*F6*w1*w2)/(288.*w3) + (C8*F6*w1*w2)/(288.*w3) - 
     -  (C1*F7*w1*w2)/(96.*w3) - (C2*F7*w1*w2)/(288.*w3) + 
     -  (C3*F7*w1*w2)/(288.*w3) + (C4*F7*w1*w2)/(96.*w3) - 
     -  (C5*F7*w1*w2)/(96.*w3) - (C6*F7*w1*w2)/(288.*w3) + 
     -  (C7*F7*w1*w2)/(288.*w3) + (C8*F7*w1*w2)/(96.*w3) - 
     -  (C1*F8*w1*w2)/(96.*w3) - (C2*F8*w1*w2)/(288.*w3) + 
     -  (C3*F8*w1*w2)/(288.*w3) + (C4*F8*w1*w2)/(96.*w3) - 
     -  (C5*F8*w1*w2)/(96.*w3) - (C6*F8*w1*w2)/(288.*w3) + 
     -  (C7*F8*w1*w2)/(288.*w3) + (C8*F8*w1*w2)/(96.*w3) + 
     -  (C1*F1*w1*w3)/(96.*w2) + (C2*F1*w1*w3)/(288.*w2) + 
     -  (C3*F1*w1*w3)/(288.*w2) + (C4*F1*w1*w3)/(96.*w2) - 
     -  (C5*F1*w1*w3)/(96.*w2) - (C6*F1*w1*w3)/(288.*w2) - 
     -  (C7*F1*w1*w3)/(288.*w2) - (C8*F1*w1*w3)/(96.*w2) + 
     -  (C1*F2*w1*w3)/(288.*w2) + (C2*F2*w1*w3)/(288.*w2) + 
     -  (C3*F2*w1*w3)/(288.*w2) + (C4*F2*w1*w3)/(288.*w2) - 
     -  (C5*F2*w1*w3)/(288.*w2) - (C6*F2*w1*w3)/(288.*w2) - 
     -  (C7*F2*w1*w3)/(288.*w2) - (C8*F2*w1*w3)/(288.*w2) + 
     -  (C1*F3*w1*w3)/(288.*w2) + (C2*F3*w1*w3)/(288.*w2) + 
     -  (C3*F3*w1*w3)/(96.*w2) + (C4*F3*w1*w3)/(96.*w2) - 
     -  (C5*F3*w1*w3)/(288.*w2) - (C6*F3*w1*w3)/(288.*w2) - 
     -  (C7*F3*w1*w3)/(96.*w2) - (C8*F3*w1*w3)/(96.*w2) + 
     -  (C1*F4*w1*w3)/(96.*w2) + (C2*F4*w1*w3)/(288.*w2) + 
     -  (C3*F4*w1*w3)/(96.*w2) + (C4*F4*w1*w3)/(32.*w2) - 
     -  (C5*F4*w1*w3)/(96.*w2) - (C6*F4*w1*w3)/(288.*w2) - 
     -  (C7*F4*w1*w3)/(96.*w2) - (C8*F4*w1*w3)/(32.*w2) + 
     -  (C1*F5*w1*w3)/(96.*w2) + (C2*F5*w1*w3)/(288.*w2) + 
     -  (C3*F5*w1*w3)/(288.*w2) + (C4*F5*w1*w3)/(96.*w2) - 
     -  (C5*F5*w1*w3)/(96.*w2) - (C6*F5*w1*w3)/(288.*w2) - 
     -  (C7*F5*w1*w3)/(288.*w2) - (C8*F5*w1*w3)/(96.*w2) + 
     -  (C1*F6*w1*w3)/(288.*w2) + (C2*F6*w1*w3)/(288.*w2) + 
     -  (C3*F6*w1*w3)/(288.*w2) + (C4*F6*w1*w3)/(288.*w2) - 
     -  (C5*F6*w1*w3)/(288.*w2) - (C6*F6*w1*w3)/(288.*w2) - 
     -  (C7*F6*w1*w3)/(288.*w2) - (C8*F6*w1*w3)/(288.*w2) + 
     -  (C1*F7*w1*w3)/(96.*w2) + (C2*F7*w1*w3)/(288.*w2) + 
     -  (C3*F7*w1*w3)/(96.*w2) + (C4*F7*w1*w3)/(32.*w2) - 
     -  (C5*F7*w1*w3)/(96.*w2) - (C6*F7*w1*w3)/(288.*w2) - 
     -  (C7*F7*w1*w3)/(96.*w2) - (C8*F7*w1*w3)/(32.*w2) + 
     -  (C1*F8*w1*w3)/(96.*w2) + (C2*F8*w1*w3)/(288.*w2) + 
     -  (C3*F8*w1*w3)/(96.*w2) + (C4*F8*w1*w3)/(32.*w2) - 
     -  (C5*F8*w1*w3)/(96.*w2) - (C6*F8*w1*w3)/(288.*w2) - 
     -  (C7*F8*w1*w3)/(96.*w2) - (C8*F8*w1*w3)/(32.*w2) + 
     -  (C1*F1*w2*w3)/(96.*w1) - (C2*F1*w2*w3)/(96.*w1) - 
     -  (C3*F1*w2*w3)/(96.*w1) + (C4*F1*w2*w3)/(96.*w1) + 
     -  (C5*F1*w2*w3)/(288.*w1) - (C6*F1*w2*w3)/(288.*w1) - 
     -  (C7*F1*w2*w3)/(288.*w1) + (C8*F1*w2*w3)/(288.*w1) + 
     -  (C1*F2*w2*w3)/(96.*w1) - (C2*F2*w2*w3)/(96.*w1) - 
     -  (C3*F2*w2*w3)/(96.*w1) + (C4*F2*w2*w3)/(96.*w1) + 
     -  (C5*F2*w2*w3)/(288.*w1) - (C6*F2*w2*w3)/(288.*w1) - 
     -  (C7*F2*w2*w3)/(288.*w1) + (C8*F2*w2*w3)/(288.*w1) + 
     -  (C1*F3*w2*w3)/(96.*w1) - (C2*F3*w2*w3)/(96.*w1) - 
     -  (C3*F3*w2*w3)/(32.*w1) + (C4*F3*w2*w3)/(32.*w1) + 
     -  (C5*F3*w2*w3)/(288.*w1) - (C6*F3*w2*w3)/(288.*w1) - 
     -  (C7*F3*w2*w3)/(96.*w1) + (C8*F3*w2*w3)/(96.*w1) + 
     -  (C1*F4*w2*w3)/(96.*w1) - (C2*F4*w2*w3)/(96.*w1) - 
     -  (C3*F4*w2*w3)/(32.*w1) + (C4*F4*w2*w3)/(32.*w1) + 
     -  (C5*F4*w2*w3)/(288.*w1) - (C6*F4*w2*w3)/(288.*w1) - 
     -  (C7*F4*w2*w3)/(96.*w1) + (C8*F4*w2*w3)/(96.*w1) + 
     -  (C1*F5*w2*w3)/(288.*w1) - (C2*F5*w2*w3)/(288.*w1) - 
     -  (C3*F5*w2*w3)/(288.*w1) + (C4*F5*w2*w3)/(288.*w1) + 
     -  (C5*F5*w2*w3)/(288.*w1) - (C6*F5*w2*w3)/(288.*w1) - 
     -  (C7*F5*w2*w3)/(288.*w1) + (C8*F5*w2*w3)/(288.*w1) + 
     -  (C1*F6*w2*w3)/(288.*w1) - (C2*F6*w2*w3)/(288.*w1) - 
     -  (C3*F6*w2*w3)/(288.*w1) + (C4*F6*w2*w3)/(288.*w1) + 
     -  (C5*F6*w2*w3)/(288.*w1) - (C6*F6*w2*w3)/(288.*w1) - 
     -  (C7*F6*w2*w3)/(288.*w1) + (C8*F6*w2*w3)/(288.*w1) + 
     -  (C1*F7*w2*w3)/(288.*w1) - (C2*F7*w2*w3)/(288.*w1) - 
     -  (C3*F7*w2*w3)/(96.*w1) + (C4*F7*w2*w3)/(96.*w1) + 
     -  (C5*F7*w2*w3)/(288.*w1) - (C6*F7*w2*w3)/(288.*w1) - 
     -  (C7*F7*w2*w3)/(96.*w1) + (C8*F7*w2*w3)/(96.*w1) + 
     -  (C1*F8*w2*w3)/(288.*w1) - (C2*F8*w2*w3)/(288.*w1) - 
     -  (C3*F8*w2*w3)/(96.*w1) + (C4*F8*w2*w3)/(96.*w1) + 
     -  (C5*F8*w2*w3)/(288.*w1) - (C6*F8*w2*w3)/(288.*w1) - 
     -  (C7*F8*w2*w3)/(96.*w1) + (C8*F8*w2*w3)/(96.*w1)
     	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 5
	real*8 Function  Adjoint_source_5(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_5=
     -   (C1*F1*w1*w2)/(96.*w3) + (C2*F1*w1*w2)/(288.*w3) - 
     -  (C3*F1*w1*w2)/(288.*w3) - (C4*F1*w1*w2)/(96.*w3) + 
     -  (C5*F1*w1*w2)/(96.*w3) + (C6*F1*w1*w2)/(288.*w3) - 
     -  (C7*F1*w1*w2)/(288.*w3) - (C8*F1*w1*w2)/(96.*w3) + 
     -  (C1*F2*w1*w2)/(288.*w3) + (C2*F2*w1*w2)/(288.*w3) - 
     -  (C3*F2*w1*w2)/(288.*w3) - (C4*F2*w1*w2)/(288.*w3) + 
     -  (C5*F2*w1*w2)/(288.*w3) + (C6*F2*w1*w2)/(288.*w3) - 
     -  (C7*F2*w1*w2)/(288.*w3) - (C8*F2*w1*w2)/(288.*w3) + 
     -  (C1*F3*w1*w2)/(288.*w3) + (C2*F3*w1*w2)/(288.*w3) - 
     -  (C3*F3*w1*w2)/(288.*w3) - (C4*F3*w1*w2)/(288.*w3) + 
     -  (C5*F3*w1*w2)/(288.*w3) + (C6*F3*w1*w2)/(288.*w3) - 
     -  (C7*F3*w1*w2)/(288.*w3) - (C8*F3*w1*w2)/(288.*w3) + 
     -  (C1*F4*w1*w2)/(96.*w3) + (C2*F4*w1*w2)/(288.*w3) - 
     -  (C3*F4*w1*w2)/(288.*w3) - (C4*F4*w1*w2)/(96.*w3) + 
     -  (C5*F4*w1*w2)/(96.*w3) + (C6*F4*w1*w2)/(288.*w3) - 
     -  (C7*F4*w1*w2)/(288.*w3) - (C8*F4*w1*w2)/(96.*w3) + 
     -  (C1*F5*w1*w2)/(96.*w3) + (C2*F5*w1*w2)/(288.*w3) - 
     -  (C3*F5*w1*w2)/(288.*w3) - (C4*F5*w1*w2)/(96.*w3) + 
     -  (C5*F5*w1*w2)/(32.*w3) + (C6*F5*w1*w2)/(96.*w3) - 
     -  (C7*F5*w1*w2)/(96.*w3) - (C8*F5*w1*w2)/(32.*w3) + 
     -  (C1*F6*w1*w2)/(288.*w3) + (C2*F6*w1*w2)/(288.*w3) - 
     -  (C3*F6*w1*w2)/(288.*w3) - (C4*F6*w1*w2)/(288.*w3) + 
     -  (C5*F6*w1*w2)/(96.*w3) + (C6*F6*w1*w2)/(96.*w3) - 
     -  (C7*F6*w1*w2)/(96.*w3) - (C8*F6*w1*w2)/(96.*w3) + 
     -  (C1*F7*w1*w2)/(96.*w3) + (C2*F7*w1*w2)/(288.*w3) - 
     -  (C3*F7*w1*w2)/(288.*w3) - (C4*F7*w1*w2)/(96.*w3) + 
     -  (C5*F7*w1*w2)/(32.*w3) + (C6*F7*w1*w2)/(96.*w3) - 
     -  (C7*F7*w1*w2)/(96.*w3) - (C8*F7*w1*w2)/(32.*w3) + 
     -  (C1*F8*w1*w2)/(96.*w3) + (C2*F8*w1*w2)/(288.*w3) - 
     -  (C3*F8*w1*w2)/(288.*w3) - (C4*F8*w1*w2)/(96.*w3) + 
     -  (C5*F8*w1*w2)/(32.*w3) + (C6*F8*w1*w2)/(96.*w3) - 
     -  (C7*F8*w1*w2)/(96.*w3) - (C8*F8*w1*w2)/(32.*w3) - 
     -  (C1*F1*w1*w3)/(32.*w2) - (C2*F1*w1*w3)/(96.*w2) - 
     -  (C3*F1*w1*w3)/(288.*w2) - (C4*F1*w1*w3)/(96.*w2) + 
     -  (C5*F1*w1*w3)/(32.*w2) + (C6*F1*w1*w3)/(96.*w2) + 
     -  (C7*F1*w1*w3)/(288.*w2) + (C8*F1*w1*w3)/(96.*w2) - 
     -  (C1*F2*w1*w3)/(96.*w2) - (C2*F2*w1*w3)/(96.*w2) - 
     -  (C3*F2*w1*w3)/(288.*w2) - (C4*F2*w1*w3)/(288.*w2) + 
     -  (C5*F2*w1*w3)/(96.*w2) + (C6*F2*w1*w3)/(96.*w2) + 
     -  (C7*F2*w1*w3)/(288.*w2) + (C8*F2*w1*w3)/(288.*w2) - 
     -  (C1*F3*w1*w3)/(288.*w2) - (C2*F3*w1*w3)/(288.*w2) - 
     -  (C3*F3*w1*w3)/(288.*w2) - (C4*F3*w1*w3)/(288.*w2) + 
     -  (C5*F3*w1*w3)/(288.*w2) + (C6*F3*w1*w3)/(288.*w2) + 
     -  (C7*F3*w1*w3)/(288.*w2) + (C8*F3*w1*w3)/(288.*w2) - 
     -  (C1*F4*w1*w3)/(96.*w2) - (C2*F4*w1*w3)/(288.*w2) - 
     -  (C3*F4*w1*w3)/(288.*w2) - (C4*F4*w1*w3)/(96.*w2) + 
     -  (C5*F4*w1*w3)/(96.*w2) + (C6*F4*w1*w3)/(288.*w2) + 
     -  (C7*F4*w1*w3)/(288.*w2) + (C8*F4*w1*w3)/(96.*w2) - 
     -  (C1*F5*w1*w3)/(32.*w2) - (C2*F5*w1*w3)/(96.*w2) - 
     -  (C3*F5*w1*w3)/(288.*w2) - (C4*F5*w1*w3)/(96.*w2) + 
     -  (C5*F5*w1*w3)/(32.*w2) + (C6*F5*w1*w3)/(96.*w2) + 
     -  (C7*F5*w1*w3)/(288.*w2) + (C8*F5*w1*w3)/(96.*w2) - 
     -  (C1*F6*w1*w3)/(96.*w2) - (C2*F6*w1*w3)/(96.*w2) - 
     -  (C3*F6*w1*w3)/(288.*w2) - (C4*F6*w1*w3)/(288.*w2) + 
     -  (C5*F6*w1*w3)/(96.*w2) + (C6*F6*w1*w3)/(96.*w2) + 
     -  (C7*F6*w1*w3)/(288.*w2) + (C8*F6*w1*w3)/(288.*w2) - 
     -  (C1*F7*w1*w3)/(96.*w2) - (C2*F7*w1*w3)/(288.*w2) - 
     -  (C3*F7*w1*w3)/(288.*w2) - (C4*F7*w1*w3)/(96.*w2) + 
     -  (C5*F7*w1*w3)/(96.*w2) + (C6*F7*w1*w3)/(288.*w2) + 
     -  (C7*F7*w1*w3)/(288.*w2) + (C8*F7*w1*w3)/(96.*w2) - 
     -  (C1*F8*w1*w3)/(96.*w2) - (C2*F8*w1*w3)/(288.*w2) - 
     -  (C3*F8*w1*w3)/(288.*w2) - (C4*F8*w1*w3)/(96.*w2) + 
     -  (C5*F8*w1*w3)/(96.*w2) + (C6*F8*w1*w3)/(288.*w2) + 
     -  (C7*F8*w1*w3)/(288.*w2) + (C8*F8*w1*w3)/(96.*w2) + 
     -  (C1*F1*w2*w3)/(96.*w1) - (C2*F1*w2*w3)/(96.*w1) - 
     -  (C3*F1*w2*w3)/(288.*w1) + (C4*F1*w2*w3)/(288.*w1) + 
     -  (C5*F1*w2*w3)/(96.*w1) - (C6*F1*w2*w3)/(96.*w1) - 
     -  (C7*F1*w2*w3)/(288.*w1) + (C8*F1*w2*w3)/(288.*w1) + 
     -  (C1*F2*w2*w3)/(96.*w1) - (C2*F2*w2*w3)/(96.*w1) - 
     -  (C3*F2*w2*w3)/(288.*w1) + (C4*F2*w2*w3)/(288.*w1) + 
     -  (C5*F2*w2*w3)/(96.*w1) - (C6*F2*w2*w3)/(96.*w1) - 
     -  (C7*F2*w2*w3)/(288.*w1) + (C8*F2*w2*w3)/(288.*w1) + 
     -  (C1*F3*w2*w3)/(288.*w1) - (C2*F3*w2*w3)/(288.*w1) - 
     -  (C3*F3*w2*w3)/(288.*w1) + (C4*F3*w2*w3)/(288.*w1) + 
     -  (C5*F3*w2*w3)/(288.*w1) - (C6*F3*w2*w3)/(288.*w1) - 
     -  (C7*F3*w2*w3)/(288.*w1) + (C8*F3*w2*w3)/(288.*w1) + 
     -  (C1*F4*w2*w3)/(288.*w1) - (C2*F4*w2*w3)/(288.*w1) - 
     -  (C3*F4*w2*w3)/(288.*w1) + (C4*F4*w2*w3)/(288.*w1) + 
     -  (C5*F4*w2*w3)/(288.*w1) - (C6*F4*w2*w3)/(288.*w1) - 
     -  (C7*F4*w2*w3)/(288.*w1) + (C8*F4*w2*w3)/(288.*w1) + 
     -  (C1*F5*w2*w3)/(96.*w1) - (C2*F5*w2*w3)/(96.*w1) - 
     -  (C3*F5*w2*w3)/(288.*w1) + (C4*F5*w2*w3)/(288.*w1) + 
     -  (C5*F5*w2*w3)/(32.*w1) - (C6*F5*w2*w3)/(32.*w1) - 
     -  (C7*F5*w2*w3)/(96.*w1) + (C8*F5*w2*w3)/(96.*w1) + 
     -  (C1*F6*w2*w3)/(96.*w1) - (C2*F6*w2*w3)/(96.*w1) - 
     -  (C3*F6*w2*w3)/(288.*w1) + (C4*F6*w2*w3)/(288.*w1) + 
     -  (C5*F6*w2*w3)/(32.*w1) - (C6*F6*w2*w3)/(32.*w1) - 
     -  (C7*F6*w2*w3)/(96.*w1) + (C8*F6*w2*w3)/(96.*w1) + 
     -  (C1*F7*w2*w3)/(288.*w1) - (C2*F7*w2*w3)/(288.*w1) - 
     -  (C3*F7*w2*w3)/(288.*w1) + (C4*F7*w2*w3)/(288.*w1) + 
     -  (C5*F7*w2*w3)/(96.*w1) - (C6*F7*w2*w3)/(96.*w1) - 
     -  (C7*F7*w2*w3)/(96.*w1) + (C8*F7*w2*w3)/(96.*w1) + 
     -  (C1*F8*w2*w3)/(288.*w1) - (C2*F8*w2*w3)/(288.*w1) - 
     -  (C3*F8*w2*w3)/(288.*w1) + (C4*F8*w2*w3)/(288.*w1) + 
     -  (C5*F8*w2*w3)/(96.*w1) - (C6*F8*w2*w3)/(96.*w1) - 
     -  (C7*F8*w2*w3)/(96.*w1) + (C8*F8*w2*w3)/(96.*w1)  
     
     	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 6
	real*8 Function  Adjoint_source_6(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_6=
     -   (C1*F1*w1*w2)/(288.*w3) + (C2*F1*w1*w2)/(288.*w3) - 
     -  (C3*F1*w1*w2)/(288.*w3) - (C4*F1*w1*w2)/(288.*w3) + 
     -  (C5*F1*w1*w2)/(288.*w3) + (C6*F1*w1*w2)/(288.*w3) - 
     -  (C7*F1*w1*w2)/(288.*w3) - (C8*F1*w1*w2)/(288.*w3) + 
     -  (C1*F2*w1*w2)/(288.*w3) + (C2*F2*w1*w2)/(96.*w3) - 
     -  (C3*F2*w1*w2)/(96.*w3) - (C4*F2*w1*w2)/(288.*w3) + 
     -  (C5*F2*w1*w2)/(288.*w3) + (C6*F2*w1*w2)/(96.*w3) - 
     -  (C7*F2*w1*w2)/(96.*w3) - (C8*F2*w1*w2)/(288.*w3) + 
     -  (C1*F3*w1*w2)/(288.*w3) + (C2*F3*w1*w2)/(96.*w3) - 
     -  (C3*F3*w1*w2)/(96.*w3) - (C4*F3*w1*w2)/(288.*w3) + 
     -  (C5*F3*w1*w2)/(288.*w3) + (C6*F3*w1*w2)/(96.*w3) - 
     -  (C7*F3*w1*w2)/(96.*w3) - (C8*F3*w1*w2)/(288.*w3) + 
     -  (C1*F4*w1*w2)/(288.*w3) + (C2*F4*w1*w2)/(288.*w3) - 
     -  (C3*F4*w1*w2)/(288.*w3) - (C4*F4*w1*w2)/(288.*w3) + 
     -  (C5*F4*w1*w2)/(288.*w3) + (C6*F4*w1*w2)/(288.*w3) - 
     -  (C7*F4*w1*w2)/(288.*w3) - (C8*F4*w1*w2)/(288.*w3) + 
     -  (C1*F5*w1*w2)/(288.*w3) + (C2*F5*w1*w2)/(288.*w3) - 
     -  (C3*F5*w1*w2)/(288.*w3) - (C4*F5*w1*w2)/(288.*w3) + 
     -  (C5*F5*w1*w2)/(96.*w3) + (C6*F5*w1*w2)/(96.*w3) - 
     -  (C7*F5*w1*w2)/(96.*w3) - (C8*F5*w1*w2)/(96.*w3) + 
     -  (C1*F6*w1*w2)/(288.*w3) + (C2*F6*w1*w2)/(96.*w3) - 
     -  (C3*F6*w1*w2)/(96.*w3) - (C4*F6*w1*w2)/(288.*w3) + 
     -  (C5*F6*w1*w2)/(96.*w3) + (C6*F6*w1*w2)/(32.*w3) - 
     -  (C7*F6*w1*w2)/(32.*w3) - (C8*F6*w1*w2)/(96.*w3) + 
     -  (C1*F7*w1*w2)/(288.*w3) + (C2*F7*w1*w2)/(288.*w3) - 
     -  (C3*F7*w1*w2)/(288.*w3) - (C4*F7*w1*w2)/(288.*w3) + 
     -  (C5*F7*w1*w2)/(96.*w3) + (C6*F7*w1*w2)/(96.*w3) - 
     -  (C7*F7*w1*w2)/(96.*w3) - (C8*F7*w1*w2)/(96.*w3) + 
     -  (C1*F8*w1*w2)/(288.*w3) + (C2*F8*w1*w2)/(288.*w3) - 
     -  (C3*F8*w1*w2)/(288.*w3) - (C4*F8*w1*w2)/(288.*w3) + 
     -  (C5*F8*w1*w2)/(96.*w3) + (C6*F8*w1*w2)/(96.*w3) - 
     -  (C7*F8*w1*w2)/(96.*w3) - (C8*F8*w1*w2)/(96.*w3) - 
     -  (C1*F1*w1*w3)/(96.*w2) - (C2*F1*w1*w3)/(96.*w2) - 
     -  (C3*F1*w1*w3)/(288.*w2) - (C4*F1*w1*w3)/(288.*w2) + 
     -  (C5*F1*w1*w3)/(96.*w2) + (C6*F1*w1*w3)/(96.*w2) + 
     -  (C7*F1*w1*w3)/(288.*w2) + (C8*F1*w1*w3)/(288.*w2) - 
     -  (C1*F2*w1*w3)/(96.*w2) - (C2*F2*w1*w3)/(32.*w2) - 
     -  (C3*F2*w1*w3)/(96.*w2) - (C4*F2*w1*w3)/(288.*w2) + 
     -  (C5*F2*w1*w3)/(96.*w2) + (C6*F2*w1*w3)/(32.*w2) + 
     -  (C7*F2*w1*w3)/(96.*w2) + (C8*F2*w1*w3)/(288.*w2) - 
     -  (C1*F3*w1*w3)/(288.*w2) - (C2*F3*w1*w3)/(96.*w2) - 
     -  (C3*F3*w1*w3)/(96.*w2) - (C4*F3*w1*w3)/(288.*w2) + 
     -  (C5*F3*w1*w3)/(288.*w2) + (C6*F3*w1*w3)/(96.*w2) + 
     -  (C7*F3*w1*w3)/(96.*w2) + (C8*F3*w1*w3)/(288.*w2) - 
     -  (C1*F4*w1*w3)/(288.*w2) - (C2*F4*w1*w3)/(288.*w2) - 
     -  (C3*F4*w1*w3)/(288.*w2) - (C4*F4*w1*w3)/(288.*w2) + 
     -  (C5*F4*w1*w3)/(288.*w2) + (C6*F4*w1*w3)/(288.*w2) + 
     -  (C7*F4*w1*w3)/(288.*w2) + (C8*F4*w1*w3)/(288.*w2) - 
     -  (C1*F5*w1*w3)/(96.*w2) - (C2*F5*w1*w3)/(96.*w2) - 
     -  (C3*F5*w1*w3)/(288.*w2) - (C4*F5*w1*w3)/(288.*w2) + 
     -  (C5*F5*w1*w3)/(96.*w2) + (C6*F5*w1*w3)/(96.*w2) + 
     -  (C7*F5*w1*w3)/(288.*w2) + (C8*F5*w1*w3)/(288.*w2) - 
     -  (C1*F6*w1*w3)/(96.*w2) - (C2*F6*w1*w3)/(32.*w2) - 
     -  (C3*F6*w1*w3)/(96.*w2) - (C4*F6*w1*w3)/(288.*w2) + 
     -  (C5*F6*w1*w3)/(96.*w2) + (C6*F6*w1*w3)/(32.*w2) + 
     -  (C7*F6*w1*w3)/(96.*w2) + (C8*F6*w1*w3)/(288.*w2) - 
     -  (C1*F7*w1*w3)/(288.*w2) - (C2*F7*w1*w3)/(288.*w2) - 
     -  (C3*F7*w1*w3)/(288.*w2) - (C4*F7*w1*w3)/(288.*w2) + 
     -  (C5*F7*w1*w3)/(288.*w2) + (C6*F7*w1*w3)/(288.*w2) + 
     -  (C7*F7*w1*w3)/(288.*w2) + (C8*F7*w1*w3)/(288.*w2) - 
     -  (C1*F8*w1*w3)/(288.*w2) - (C2*F8*w1*w3)/(288.*w2) - 
     -  (C3*F8*w1*w3)/(288.*w2) - (C4*F8*w1*w3)/(288.*w2) + 
     -  (C5*F8*w1*w3)/(288.*w2) + (C6*F8*w1*w3)/(288.*w2) + 
     -  (C7*F8*w1*w3)/(288.*w2) + (C8*F8*w1*w3)/(288.*w2) - 
     -  (C1*F1*w2*w3)/(96.*w1) + (C2*F1*w2*w3)/(96.*w1) + 
     -  (C3*F1*w2*w3)/(288.*w1) - (C4*F1*w2*w3)/(288.*w1) - 
     -  (C5*F1*w2*w3)/(96.*w1) + (C6*F1*w2*w3)/(96.*w1) + 
     -  (C7*F1*w2*w3)/(288.*w1) - (C8*F1*w2*w3)/(288.*w1) - 
     -  (C1*F2*w2*w3)/(96.*w1) + (C2*F2*w2*w3)/(96.*w1) + 
     -  (C3*F2*w2*w3)/(288.*w1) - (C4*F2*w2*w3)/(288.*w1) - 
     -  (C5*F2*w2*w3)/(96.*w1) + (C6*F2*w2*w3)/(96.*w1) + 
     -  (C7*F2*w2*w3)/(288.*w1) - (C8*F2*w2*w3)/(288.*w1) - 
     -  (C1*F3*w2*w3)/(288.*w1) + (C2*F3*w2*w3)/(288.*w1) + 
     -  (C3*F3*w2*w3)/(288.*w1) - (C4*F3*w2*w3)/(288.*w1) - 
     -  (C5*F3*w2*w3)/(288.*w1) + (C6*F3*w2*w3)/(288.*w1) + 
     -  (C7*F3*w2*w3)/(288.*w1) - (C8*F3*w2*w3)/(288.*w1) - 
     -  (C1*F4*w2*w3)/(288.*w1) + (C2*F4*w2*w3)/(288.*w1) + 
     -  (C3*F4*w2*w3)/(288.*w1) - (C4*F4*w2*w3)/(288.*w1) - 
     -  (C5*F4*w2*w3)/(288.*w1) + (C6*F4*w2*w3)/(288.*w1) + 
     -  (C7*F4*w2*w3)/(288.*w1) - (C8*F4*w2*w3)/(288.*w1) - 
     -  (C1*F5*w2*w3)/(96.*w1) + (C2*F5*w2*w3)/(96.*w1) + 
     -  (C3*F5*w2*w3)/(288.*w1) - (C4*F5*w2*w3)/(288.*w1) - 
     -  (C5*F5*w2*w3)/(32.*w1) + (C6*F5*w2*w3)/(32.*w1) + 
     -  (C7*F5*w2*w3)/(96.*w1) - (C8*F5*w2*w3)/(96.*w1) - 
     -  (C1*F6*w2*w3)/(96.*w1) + (C2*F6*w2*w3)/(96.*w1) + 
     -  (C3*F6*w2*w3)/(288.*w1) - (C4*F6*w2*w3)/(288.*w1) - 
     -  (C5*F6*w2*w3)/(32.*w1) + (C6*F6*w2*w3)/(32.*w1) + 
     -  (C7*F6*w2*w3)/(96.*w1) - (C8*F6*w2*w3)/(96.*w1) - 
     -  (C1*F7*w2*w3)/(288.*w1) + (C2*F7*w2*w3)/(288.*w1) + 
     -  (C3*F7*w2*w3)/(288.*w1) - (C4*F7*w2*w3)/(288.*w1) - 
     -  (C5*F7*w2*w3)/(96.*w1) + (C6*F7*w2*w3)/(96.*w1) + 
     -  (C7*F7*w2*w3)/(96.*w1) - (C8*F7*w2*w3)/(96.*w1) - 
     -  (C1*F8*w2*w3)/(288.*w1) + (C2*F8*w2*w3)/(288.*w1) + 
     -  (C3*F8*w2*w3)/(288.*w1) - (C4*F8*w2*w3)/(288.*w1) - 
     -  (C5*F8*w2*w3)/(96.*w1) + (C6*F8*w2*w3)/(96.*w1) + 
     -  (C7*F8*w2*w3)/(96.*w1) - (C8*F8*w2*w3)/(96.*w1)     
     	return
	end


****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 7
	real*8 Function  Adjoint_source_7(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_7=
     -   -(C1*F1*w1*w2)/(288.*w3) - (C2*F1*w1*w2)/(288.*w3) + 
     -  (C3*F1*w1*w2)/(288.*w3) + (C4*F1*w1*w2)/(288.*w3) - 
     -  (C5*F1*w1*w2)/(288.*w3) - (C6*F1*w1*w2)/(288.*w3) + 
     -  (C7*F1*w1*w2)/(288.*w3) + (C8*F1*w1*w2)/(288.*w3) - 
     -  (C1*F2*w1*w2)/(288.*w3) - (C2*F2*w1*w2)/(96.*w3) + 
     -  (C3*F2*w1*w2)/(96.*w3) + (C4*F2*w1*w2)/(288.*w3) - 
     -  (C5*F2*w1*w2)/(288.*w3) - (C6*F2*w1*w2)/(96.*w3) + 
     -  (C7*F2*w1*w2)/(96.*w3) + (C8*F2*w1*w2)/(288.*w3) - 
     -  (C1*F3*w1*w2)/(288.*w3) - (C2*F3*w1*w2)/(96.*w3) + 
     -  (C3*F3*w1*w2)/(96.*w3) + (C4*F3*w1*w2)/(288.*w3) - 
     -  (C5*F3*w1*w2)/(288.*w3) - (C6*F3*w1*w2)/(96.*w3) + 
     -  (C7*F3*w1*w2)/(96.*w3) + (C8*F3*w1*w2)/(288.*w3) - 
     -  (C1*F4*w1*w2)/(288.*w3) - (C2*F4*w1*w2)/(288.*w3) + 
     -  (C3*F4*w1*w2)/(288.*w3) + (C4*F4*w1*w2)/(288.*w3) - 
     -  (C5*F4*w1*w2)/(288.*w3) - (C6*F4*w1*w2)/(288.*w3) + 
     -  (C7*F4*w1*w2)/(288.*w3) + (C8*F4*w1*w2)/(288.*w3) - 
     -  (C1*F5*w1*w2)/(288.*w3) - (C2*F5*w1*w2)/(288.*w3) + 
     -  (C3*F5*w1*w2)/(288.*w3) + (C4*F5*w1*w2)/(288.*w3) - 
     -  (C5*F5*w1*w2)/(96.*w3) - (C6*F5*w1*w2)/(96.*w3) + 
     -  (C7*F5*w1*w2)/(96.*w3) + (C8*F5*w1*w2)/(96.*w3) - 
     -  (C1*F6*w1*w2)/(288.*w3) - (C2*F6*w1*w2)/(96.*w3) + 
     -  (C3*F6*w1*w2)/(96.*w3) + (C4*F6*w1*w2)/(288.*w3) - 
     -  (C5*F6*w1*w2)/(96.*w3) - (C6*F6*w1*w2)/(32.*w3) + 
     -  (C7*F6*w1*w2)/(32.*w3) + (C8*F6*w1*w2)/(96.*w3) - 
     -  (C1*F7*w1*w2)/(288.*w3) - (C2*F7*w1*w2)/(288.*w3) + 
     -  (C3*F7*w1*w2)/(288.*w3) + (C4*F7*w1*w2)/(288.*w3) - 
     -  (C5*F7*w1*w2)/(96.*w3) - (C6*F7*w1*w2)/(96.*w3) + 
     -  (C7*F7*w1*w2)/(96.*w3) + (C8*F7*w1*w2)/(96.*w3) - 
     -  (C1*F8*w1*w2)/(288.*w3) - (C2*F8*w1*w2)/(288.*w3) + 
     -  (C3*F8*w1*w2)/(288.*w3) + (C4*F8*w1*w2)/(288.*w3) - 
     -  (C5*F8*w1*w2)/(96.*w3) - (C6*F8*w1*w2)/(96.*w3) + 
     -  (C7*F8*w1*w2)/(96.*w3) + (C8*F8*w1*w2)/(96.*w3) - 
     -  (C1*F1*w1*w3)/(288.*w2) - (C2*F1*w1*w3)/(288.*w2) - 
     -  (C3*F1*w1*w3)/(288.*w2) - (C4*F1*w1*w3)/(288.*w2) + 
     -  (C5*F1*w1*w3)/(288.*w2) + (C6*F1*w1*w3)/(288.*w2) + 
     -  (C7*F1*w1*w3)/(288.*w2) + (C8*F1*w1*w3)/(288.*w2) - 
     -  (C1*F2*w1*w3)/(288.*w2) - (C2*F2*w1*w3)/(96.*w2) - 
     -  (C3*F2*w1*w3)/(96.*w2) - (C4*F2*w1*w3)/(288.*w2) + 
     -  (C5*F2*w1*w3)/(288.*w2) + (C6*F2*w1*w3)/(96.*w2) + 
     -  (C7*F2*w1*w3)/(96.*w2) + (C8*F2*w1*w3)/(288.*w2) - 
     -  (C1*F3*w1*w3)/(288.*w2) - (C2*F3*w1*w3)/(96.*w2) - 
     -  (C3*F3*w1*w3)/(32.*w2) - (C4*F3*w1*w3)/(96.*w2) + 
     -  (C5*F3*w1*w3)/(288.*w2) + (C6*F3*w1*w3)/(96.*w2) + 
     -  (C7*F3*w1*w3)/(32.*w2) + (C8*F3*w1*w3)/(96.*w2) - 
     -  (C1*F4*w1*w3)/(288.*w2) - (C2*F4*w1*w3)/(288.*w2) - 
     -  (C3*F4*w1*w3)/(96.*w2) - (C4*F4*w1*w3)/(96.*w2) + 
     -  (C5*F4*w1*w3)/(288.*w2) + (C6*F4*w1*w3)/(288.*w2) + 
     -  (C7*F4*w1*w3)/(96.*w2) + (C8*F4*w1*w3)/(96.*w2) - 
     -  (C1*F5*w1*w3)/(288.*w2) - (C2*F5*w1*w3)/(288.*w2) - 
     -  (C3*F5*w1*w3)/(288.*w2) - (C4*F5*w1*w3)/(288.*w2) + 
     -  (C5*F5*w1*w3)/(288.*w2) + (C6*F5*w1*w3)/(288.*w2) + 
     -  (C7*F5*w1*w3)/(288.*w2) + (C8*F5*w1*w3)/(288.*w2) - 
     -  (C1*F6*w1*w3)/(288.*w2) - (C2*F6*w1*w3)/(96.*w2) - 
     -  (C3*F6*w1*w3)/(96.*w2) - (C4*F6*w1*w3)/(288.*w2) + 
     -  (C5*F6*w1*w3)/(288.*w2) + (C6*F6*w1*w3)/(96.*w2) + 
     -  (C7*F6*w1*w3)/(96.*w2) + (C8*F6*w1*w3)/(288.*w2) - 
     -  (C1*F7*w1*w3)/(288.*w2) - (C2*F7*w1*w3)/(288.*w2) - 
     -  (C3*F7*w1*w3)/(96.*w2) - (C4*F7*w1*w3)/(96.*w2) + 
     -  (C5*F7*w1*w3)/(288.*w2) + (C6*F7*w1*w3)/(288.*w2) + 
     -  (C7*F7*w1*w3)/(96.*w2) + (C8*F7*w1*w3)/(96.*w2) - 
     -  (C1*F8*w1*w3)/(288.*w2) - (C2*F8*w1*w3)/(288.*w2) - 
     -  (C3*F8*w1*w3)/(96.*w2) - (C4*F8*w1*w3)/(96.*w2) + 
     -  (C5*F8*w1*w3)/(288.*w2) + (C6*F8*w1*w3)/(288.*w2) + 
     -  (C7*F8*w1*w3)/(96.*w2) + (C8*F8*w1*w3)/(96.*w2) - 
     -  (C1*F1*w2*w3)/(288.*w1) + (C2*F1*w2*w3)/(288.*w1) + 
     -  (C3*F1*w2*w3)/(288.*w1) - (C4*F1*w2*w3)/(288.*w1) - 
     -  (C5*F1*w2*w3)/(288.*w1) + (C6*F1*w2*w3)/(288.*w1) + 
     -  (C7*F1*w2*w3)/(288.*w1) - (C8*F1*w2*w3)/(288.*w1) - 
     -  (C1*F2*w2*w3)/(288.*w1) + (C2*F2*w2*w3)/(288.*w1) + 
     -  (C3*F2*w2*w3)/(288.*w1) - (C4*F2*w2*w3)/(288.*w1) - 
     -  (C5*F2*w2*w3)/(288.*w1) + (C6*F2*w2*w3)/(288.*w1) + 
     -  (C7*F2*w2*w3)/(288.*w1) - (C8*F2*w2*w3)/(288.*w1) - 
     -  (C1*F3*w2*w3)/(288.*w1) + (C2*F3*w2*w3)/(288.*w1) + 
     -  (C3*F3*w2*w3)/(96.*w1) - (C4*F3*w2*w3)/(96.*w1) - 
     -  (C5*F3*w2*w3)/(288.*w1) + (C6*F3*w2*w3)/(288.*w1) + 
     -  (C7*F3*w2*w3)/(96.*w1) - (C8*F3*w2*w3)/(96.*w1) - 
     -  (C1*F4*w2*w3)/(288.*w1) + (C2*F4*w2*w3)/(288.*w1) + 
     -  (C3*F4*w2*w3)/(96.*w1) - (C4*F4*w2*w3)/(96.*w1) - 
     -  (C5*F4*w2*w3)/(288.*w1) + (C6*F4*w2*w3)/(288.*w1) + 
     -  (C7*F4*w2*w3)/(96.*w1) - (C8*F4*w2*w3)/(96.*w1) - 
     -  (C1*F5*w2*w3)/(288.*w1) + (C2*F5*w2*w3)/(288.*w1) + 
     -  (C3*F5*w2*w3)/(288.*w1) - (C4*F5*w2*w3)/(288.*w1) - 
     -  (C5*F5*w2*w3)/(96.*w1) + (C6*F5*w2*w3)/(96.*w1) + 
     -  (C7*F5*w2*w3)/(96.*w1) - (C8*F5*w2*w3)/(96.*w1) - 
     -  (C1*F6*w2*w3)/(288.*w1) + (C2*F6*w2*w3)/(288.*w1) + 
     -  (C3*F6*w2*w3)/(288.*w1) - (C4*F6*w2*w3)/(288.*w1) - 
     -  (C5*F6*w2*w3)/(96.*w1) + (C6*F6*w2*w3)/(96.*w1) + 
     -  (C7*F6*w2*w3)/(96.*w1) - (C8*F6*w2*w3)/(96.*w1) - 
     -  (C1*F7*w2*w3)/(288.*w1) + (C2*F7*w2*w3)/(288.*w1) + 
     -  (C3*F7*w2*w3)/(96.*w1) - (C4*F7*w2*w3)/(96.*w1) - 
     -  (C5*F7*w2*w3)/(96.*w1) + (C6*F7*w2*w3)/(96.*w1) + 
     -  (C7*F7*w2*w3)/(32.*w1) - (C8*F7*w2*w3)/(32.*w1) - 
     -  (C1*F8*w2*w3)/(288.*w1) + (C2*F8*w2*w3)/(288.*w1) + 
     -  (C3*F8*w2*w3)/(96.*w1) - (C4*F8*w2*w3)/(96.*w1) - 
     -  (C5*F8*w2*w3)/(96.*w1) + (C6*F8*w2*w3)/(96.*w1) + 
     -  (C7*F8*w2*w3)/(32.*w1) - (C8*F8*w2*w3)/(32.*w1)
     	return
	end

****************************************************************
****************************************************************
!----subroutine calculating source term of head adjoint equation for node 8
	real*8 Function  Adjoint_source_8(w1,w2,w3,meanC,meanadjC)
	implicit none
	real*8 w1,w2,w3
	real*8 meanC(8),meanadjC(8)
	real*8 c1,c2,c3,c4,c5,c6,c7,c8
	real*8 f1,f2,f3,f4,f5,f6,f7,f8
	c1=meanC(1)
	c2=meanC(2)
	c3=meanC(3)
	c4=meanC(4)
	c5=meanC(5)
	c6=meanC(6)
	c7=meanC(7)
	c8=meanC(8)
	f1=meanadjc(1)
	f2=meanadjc(2)
	f3=meanadjc(3)
	f4=meanadjc(4)
	f5=meanadjc(5)
	f6=meanadjc(6)
	f7=meanadjc(7)
	f8=meanadjc(8)

	Adjoint_source_8=
     -   -(C1*F1*w1*w2)/(96.*w3) - (C2*F1*w1*w2)/(288.*w3) + 
     -  (C3*F1*w1*w2)/(288.*w3) + (C4*F1*w1*w2)/(96.*w3) - 
     -  (C5*F1*w1*w2)/(96.*w3) - (C6*F1*w1*w2)/(288.*w3) + 
     -  (C7*F1*w1*w2)/(288.*w3) + (C8*F1*w1*w2)/(96.*w3) - 
     -  (C1*F2*w1*w2)/(288.*w3) - (C2*F2*w1*w2)/(288.*w3) + 
     -  (C3*F2*w1*w2)/(288.*w3) + (C4*F2*w1*w2)/(288.*w3) - 
     -  (C5*F2*w1*w2)/(288.*w3) - (C6*F2*w1*w2)/(288.*w3) + 
     -  (C7*F2*w1*w2)/(288.*w3) + (C8*F2*w1*w2)/(288.*w3) - 
     -  (C1*F3*w1*w2)/(288.*w3) - (C2*F3*w1*w2)/(288.*w3) + 
     -  (C3*F3*w1*w2)/(288.*w3) + (C4*F3*w1*w2)/(288.*w3) - 
     -  (C5*F3*w1*w2)/(288.*w3) - (C6*F3*w1*w2)/(288.*w3) + 
     -  (C7*F3*w1*w2)/(288.*w3) + (C8*F3*w1*w2)/(288.*w3) - 
     -  (C1*F4*w1*w2)/(96.*w3) - (C2*F4*w1*w2)/(288.*w3) + 
     -  (C3*F4*w1*w2)/(288.*w3) + (C4*F4*w1*w2)/(96.*w3) - 
     -  (C5*F4*w1*w2)/(96.*w3) - (C6*F4*w1*w2)/(288.*w3) + 
     -  (C7*F4*w1*w2)/(288.*w3) + (C8*F4*w1*w2)/(96.*w3) - 
     -  (C1*F5*w1*w2)/(96.*w3) - (C2*F5*w1*w2)/(288.*w3) + 
     -  (C3*F5*w1*w2)/(288.*w3) + (C4*F5*w1*w2)/(96.*w3) - 
     -  (C5*F5*w1*w2)/(32.*w3) - (C6*F5*w1*w2)/(96.*w3) + 
     -  (C7*F5*w1*w2)/(96.*w3) + (C8*F5*w1*w2)/(32.*w3) - 
     -  (C1*F6*w1*w2)/(288.*w3) - (C2*F6*w1*w2)/(288.*w3) + 
     -  (C3*F6*w1*w2)/(288.*w3) + (C4*F6*w1*w2)/(288.*w3) - 
     -  (C5*F6*w1*w2)/(96.*w3) - (C6*F6*w1*w2)/(96.*w3) + 
     -  (C7*F6*w1*w2)/(96.*w3) + (C8*F6*w1*w2)/(96.*w3) - 
     -  (C1*F7*w1*w2)/(96.*w3) - (C2*F7*w1*w2)/(288.*w3) + 
     -  (C3*F7*w1*w2)/(288.*w3) + (C4*F7*w1*w2)/(96.*w3) - 
     -  (C5*F7*w1*w2)/(32.*w3) - (C6*F7*w1*w2)/(96.*w3) + 
     -  (C7*F7*w1*w2)/(96.*w3) + (C8*F7*w1*w2)/(32.*w3) - 
     -  (C1*F8*w1*w2)/(96.*w3) - (C2*F8*w1*w2)/(288.*w3) + 
     -  (C3*F8*w1*w2)/(288.*w3) + (C4*F8*w1*w2)/(96.*w3) - 
     -  (C5*F8*w1*w2)/(32.*w3) - (C6*F8*w1*w2)/(96.*w3) + 
     -  (C7*F8*w1*w2)/(96.*w3) + (C8*F8*w1*w2)/(32.*w3) - 
     -  (C1*F1*w1*w3)/(96.*w2) - (C2*F1*w1*w3)/(288.*w2) - 
     -  (C3*F1*w1*w3)/(288.*w2) - (C4*F1*w1*w3)/(96.*w2) + 
     -  (C5*F1*w1*w3)/(96.*w2) + (C6*F1*w1*w3)/(288.*w2) + 
     -  (C7*F1*w1*w3)/(288.*w2) + (C8*F1*w1*w3)/(96.*w2) - 
     -  (C1*F2*w1*w3)/(288.*w2) - (C2*F2*w1*w3)/(288.*w2) - 
     -  (C3*F2*w1*w3)/(288.*w2) - (C4*F2*w1*w3)/(288.*w2) + 
     -  (C5*F2*w1*w3)/(288.*w2) + (C6*F2*w1*w3)/(288.*w2) + 
     -  (C7*F2*w1*w3)/(288.*w2) + (C8*F2*w1*w3)/(288.*w2) - 
     -  (C1*F3*w1*w3)/(288.*w2) - (C2*F3*w1*w3)/(288.*w2) - 
     -  (C3*F3*w1*w3)/(96.*w2) - (C4*F3*w1*w3)/(96.*w2) + 
     -  (C5*F3*w1*w3)/(288.*w2) + (C6*F3*w1*w3)/(288.*w2) + 
     -  (C7*F3*w1*w3)/(96.*w2) + (C8*F3*w1*w3)/(96.*w2) - 
     -  (C1*F4*w1*w3)/(96.*w2) - (C2*F4*w1*w3)/(288.*w2) - 
     -  (C3*F4*w1*w3)/(96.*w2) - (C4*F4*w1*w3)/(32.*w2) + 
     -  (C5*F4*w1*w3)/(96.*w2) + (C6*F4*w1*w3)/(288.*w2) + 
     -  (C7*F4*w1*w3)/(96.*w2) + (C8*F4*w1*w3)/(32.*w2) - 
     -  (C1*F5*w1*w3)/(96.*w2) - (C2*F5*w1*w3)/(288.*w2) - 
     -  (C3*F5*w1*w3)/(288.*w2) - (C4*F5*w1*w3)/(96.*w2) + 
     -  (C5*F5*w1*w3)/(96.*w2) + (C6*F5*w1*w3)/(288.*w2) + 
     -  (C7*F5*w1*w3)/(288.*w2) + (C8*F5*w1*w3)/(96.*w2) - 
     -  (C1*F6*w1*w3)/(288.*w2) - (C2*F6*w1*w3)/(288.*w2) - 
     -  (C3*F6*w1*w3)/(288.*w2) - (C4*F6*w1*w3)/(288.*w2) + 
     -  (C5*F6*w1*w3)/(288.*w2) + (C6*F6*w1*w3)/(288.*w2) + 
     -  (C7*F6*w1*w3)/(288.*w2) + (C8*F6*w1*w3)/(288.*w2) - 
     -  (C1*F7*w1*w3)/(96.*w2) - (C2*F7*w1*w3)/(288.*w2) - 
     -  (C3*F7*w1*w3)/(96.*w2) - (C4*F7*w1*w3)/(32.*w2) + 
     -  (C5*F7*w1*w3)/(96.*w2) + (C6*F7*w1*w3)/(288.*w2) + 
     -  (C7*F7*w1*w3)/(96.*w2) + (C8*F7*w1*w3)/(32.*w2) - 
     -  (C1*F8*w1*w3)/(96.*w2) - (C2*F8*w1*w3)/(288.*w2) - 
     -  (C3*F8*w1*w3)/(96.*w2) - (C4*F8*w1*w3)/(32.*w2) + 
     -  (C5*F8*w1*w3)/(96.*w2) + (C6*F8*w1*w3)/(288.*w2) + 
     -  (C7*F8*w1*w3)/(96.*w2) + (C8*F8*w1*w3)/(32.*w2) + 
     -  (C1*F1*w2*w3)/(288.*w1) - (C2*F1*w2*w3)/(288.*w1) - 
     -  (C3*F1*w2*w3)/(288.*w1) + (C4*F1*w2*w3)/(288.*w1) + 
     -  (C5*F1*w2*w3)/(288.*w1) - (C6*F1*w2*w3)/(288.*w1) - 
     -  (C7*F1*w2*w3)/(288.*w1) + (C8*F1*w2*w3)/(288.*w1) + 
     -  (C1*F2*w2*w3)/(288.*w1) - (C2*F2*w2*w3)/(288.*w1) - 
     -  (C3*F2*w2*w3)/(288.*w1) + (C4*F2*w2*w3)/(288.*w1) + 
     -  (C5*F2*w2*w3)/(288.*w1) - (C6*F2*w2*w3)/(288.*w1) - 
     -  (C7*F2*w2*w3)/(288.*w1) + (C8*F2*w2*w3)/(288.*w1) + 
     -  (C1*F3*w2*w3)/(288.*w1) - (C2*F3*w2*w3)/(288.*w1) - 
     -  (C3*F3*w2*w3)/(96.*w1) + (C4*F3*w2*w3)/(96.*w1) + 
     -  (C5*F3*w2*w3)/(288.*w1) - (C6*F3*w2*w3)/(288.*w1) - 
     -  (C7*F3*w2*w3)/(96.*w1) + (C8*F3*w2*w3)/(96.*w1) + 
     -  (C1*F4*w2*w3)/(288.*w1) - (C2*F4*w2*w3)/(288.*w1) - 
     -  (C3*F4*w2*w3)/(96.*w1) + (C4*F4*w2*w3)/(96.*w1) + 
     -  (C5*F4*w2*w3)/(288.*w1) - (C6*F4*w2*w3)/(288.*w1) - 
     -  (C7*F4*w2*w3)/(96.*w1) + (C8*F4*w2*w3)/(96.*w1) + 
     -  (C1*F5*w2*w3)/(288.*w1) - (C2*F5*w2*w3)/(288.*w1) - 
     -  (C3*F5*w2*w3)/(288.*w1) + (C4*F5*w2*w3)/(288.*w1) + 
     -  (C5*F5*w2*w3)/(96.*w1) - (C6*F5*w2*w3)/(96.*w1) - 
     -  (C7*F5*w2*w3)/(96.*w1) + (C8*F5*w2*w3)/(96.*w1) + 
     -  (C1*F6*w2*w3)/(288.*w1) - (C2*F6*w2*w3)/(288.*w1) - 
     -  (C3*F6*w2*w3)/(288.*w1) + (C4*F6*w2*w3)/(288.*w1) + 
     -  (C5*F6*w2*w3)/(96.*w1) - (C6*F6*w2*w3)/(96.*w1) - 
     -  (C7*F6*w2*w3)/(96.*w1) + (C8*F6*w2*w3)/(96.*w1) + 
     -  (C1*F7*w2*w3)/(288.*w1) - (C2*F7*w2*w3)/(288.*w1) - 
     -  (C3*F7*w2*w3)/(96.*w1) + (C4*F7*w2*w3)/(96.*w1) + 
     -  (C5*F7*w2*w3)/(96.*w1) - (C6*F7*w2*w3)/(96.*w1) - 
     -  (C7*F7*w2*w3)/(32.*w1) + (C8*F7*w2*w3)/(32.*w1) + 
     -  (C1*F8*w2*w3)/(288.*w1) - (C2*F8*w2*w3)/(288.*w1) - 
     -  (C3*F8*w2*w3)/(96.*w1) + (C4*F8*w2*w3)/(96.*w1) + 
     -  (C5*F8*w2*w3)/(96.*w1) - (C6*F8*w2*w3)/(96.*w1) - 
     -  (C7*F8*w2*w3)/(32.*w1) + (C8*F8*w2*w3)/(32.*w1)
     	return
      end
      
!*****!	calculate sensitivity array of Jcf (h: concentration; f: Conductivity )
      subroutine SensiJfc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic)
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
      
      !&&
	real*8 ccc(nnode,nts),adjic(nnode,nts_inv)
      real*8 avgadjc,forwardc,cg(8),adjc(8),avgc,forwardc2
    
      
      do n=1,nelem
          !if(n>=208 .and. n<=210) then
          !    continue
          !endif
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
                  ! dh*d(adj)
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                     adj(j)=adji(nodmat(n,j),k)
                  enddo
                  avghead=avghead/real(nus)
                  term=xk(avghead,m,1)
                  forward=term*fun(Kfltyp,pg,adj,w1,w2)
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forward
                  
                  !&&
                  ! c*dh*d(adjc)
                  avgadjc=0.
                  avgc=0.
                  do j=1,nus
                     cg(j)=ccc(nodmat(n,j),k)
                     adjc(j)=adjic(nodmat(n,j),k)
                     avgadjc=avgadjc+adjc(j)
                     avgc=avgc+cg(j)
                  enddo
                  avgadjc=avgadjc/real(nus)
                  avgc=avgc/real(nus)
                  forwardc=term*avgadjc*fun(Kfltyp,cg,pg,w1,w2) ! adjc*dh*d(c) ! Zhu
                  !forwardc=term*avgc*fun(Kfltyp,adjc,pg,w1,w2) ! c*dh*d(adjc) ! Li
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forwardc
                  !Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*term*gun(adjc,cg,pg,w1,w2,w3)
                  
                  ! Dlong*dh*dc*d(adjc)
                  avghead=0.
                  do j=1,nus
                     pg(j)=ppp(nodmat(n,j),k)
                     avghead=avghead+pg(j)
                  enddo
                  avghead=avghead/real(nus)
                  forwardc2=term*Dlong(m)*fun(Kfltyp,cg,adjc,w1,w2)!*d(pg) !!! Why missing d(pg) yu-li 2025.11.06
                  
                  !Jfh(n,ne)=Jfh(n,ne)-dt_adj(k)*forwardc2
                  !&&
               enddo
            enddo   ! End of do n = 1, nelem
      
	return
	end
      subroutine SensiJqc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic,Te)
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
      
      !&&
	real*8 ccc(nnode,nts),adjic(nnode,nts_inv),Te(nnode)
      real*8 avgadjc,forwardc,cg(8),adjc(8)
    
      
      do n=1,nelem
               ! Yu-Li 2016.01.11 Separate material and computational grid start.
               !m = nodmat(n,9)
               m = n
               ! Yu-Li 2016.01.11 Separate material and computational grid end.
               
* This is the i.c. t=0 term of the time integral
* This is the initial condition alteradjoint term
               !do j=1,la
               !     if(dabs(inversetime(j)-otime(kk))<0.001*dt) then
               !     !if(dabs(inversetime(j)-otime(kk))<(10**-13)*dt) then
               !         nn=j
               !         exit
               !     endif
               !enddo
               !avghead=0.
               !do j=1,nus
               !   avghead=avghead+pmsic(nodmat(n,j))
               !   pg(j)=pmsic(nodmat(n,j))
               !   adj(j)=adj_f(nodmat(n,j),nn)
               !enddo
               !avghead=avghead/real(nus)
               !term=xk(avghead,m,1)
               !w1=x(nodmat(n,2))-x(nodmat(n,1))
               !w2=y(nodmat(n,4))-y(nodmat(n,1))
               !
               !back=term*fun(Kfltyp,pg,adj,w1,w2)
               !Jfh(n,ne)=back
               Jfh(n,ne)=0 ! yuli 2016.09.10 added
               
* This is the t>0 term of the time integral
* At each element, do the nodal integration for all calculated 
* adjoint and mean pressure times
                do k=1,ntt
                  
                  !&&
                  ! -Dlong/Te*del(adjc)*del(c)
                  avgadjc=0.
                  do j=1,nus
                     cg(j)=ccc(nodmat(n,j),k)
                     adjc(j)=adjic(nodmat(n,j),k)
                     avgadjc=avgadjc+adjc(j)
                  enddo
                  avgadjc=avgadjc/real(nus)
                  !term=DLONG(m),DTR(m)/Te(m) !!!
                  term=DLONG(m)/Te(m) !!!
                  forwardc=term*fun(Kfltyp,cg,adjc,w1,w2)
                  
                  Jfh(n,ne)=Jfh(n,ne)-dt_adj(k)*forwardc
                  
                  ! adjc/Te*del(c)
                  adjc(:)=0
                  term=avgadjc/Te(m)
                  forwardc=term*fun(Kfltyp,cg,adjc,w1,w2)
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forwardc
                  !&&
               enddo   
            enddo   ! End of do n = 1, nelem
      
	return
	end
*******----subroutine calculates the sensitivity of concentration to porosity
	subroutine 	SensiJcTheta(i,nelem,nnode,nhwdata,samptime,nts,nus,
     *                 	      dt,nodmat,x,y,z,adj_c,
     *                          JcTheta,cms,cmic,ThetaFlag,
     *     					   q1s,q2s,q3s,nqs)				 

	use material
	implicit none
	integer i,nelem,nnode,nhwdata,samptime,nts,nus
	integer nodmat(nelem,9)
	real dt,cmic(nnode),term,avgadjc,w1,w2,w3
	real JcTheta(nelem)
	real x(nnode),y(nnode),z(nnode)
	real cms(nnode,nts),adj_c(nnode,0:nts),cg(8),adjc(8),dcg(8)
	integer n,j,lnode,k,ThetaFlag
	real sun, fun,run

	integer nqs,m
	real q1s(nnode,nqs),q2s(nnode,nqs),q3s(nnode,nqs)
	real dxx,dyy,dzz,dxy,dxz,dyz
	real q1av,q2av,q3av, v

	real,allocatable::q1(:),q2(:),q3(:)
	
	allocate(q1(nnode),q2(nnode),q3(nnode))
!	do n=1,nelem
!		JcTheta(n)=0.0
!	    if (ThetaFlag == 1) then
!          w1=x(nodmat(n,2))-x(nodmat(n,1))
!          w2=y(nodmat(n,5))-y(nodmat(n,1))
!          w3=z(nodmat(n,4))-z(nodmat(n,1))
!		do j=1,nus
!			lnode=nodmat(n,j)
!		enddo
!		do k=1,samptime
!			avgadjc=0.0
!			do j=1,nus
!				Lnode =nodmat(n,j)  !node number
!				cg(j)=cms(lnode,k)
!				adjc(j)=adj_c(lnode,k)
!				if (k == 1) dcg(j)=(cms(lnode,k)-cmic(lnode))/dt !dcg=dc/dt
!			    if (k.gt.1)	dcg(j)=(cms(lnode,k)-cms(lnode,k-1))/dt			
!			enddo
!		
!!			JcTheta(n)=JcTheta(n)-dlong(n)*por(n)*
!!     -			fun(cg,adjc,w1,w2,w3)*dt
!	  if (k .eq.0) then 
!		Q1=0.0 !assume no flow prior to tracer tests
!		Q2=0.0
!		Q3=0.0
!	  else		    
!		if (nqs ==1 )then
!			Q1=Q1S(:,nqs)
!			Q2=Q2s(:,nqs)
!			Q3=Q3s(:,nqs)
!		else
!			Q1=Q1S(:,k)
!			Q2=Q2s(:,k)
!			Q3=Q3s(:,k)
!		endif
!       endif
!		m=n
!		q1av=0.
!		q2av=0.
!		q3av=0.
!		do j=1,nus
!			m=nodmat(n,j)
!			q1av=q1av+q1(m)/nus
!			q2av=q2av+q2(m)/nus
!			q3av=q3av+q3(m)/nus
!		enddo
!		m=n	
!	    V=SQRT(Q1AV*Q1AV+Q2AV*Q2AV+Q3AV*Q3AV)
!		DXX=(DLONG(M)-DTR(M))*Q1AV*Q1AV/V+DTR(M)*V+DMOL(M)
!		DXY=(DLONG(M)-DTR(M))*Q1AV*Q2AV/V
!		DXZ=(DLONG(M)-DTR(M))*Q1AV*Q3AV/V 
!		DYY=(DLONG(M)-DTR(M))*Q2AV*Q2AV/V+DTR(M)*V+DMOL(M)
!		DYZ=(DLONG(M)-DTR(M))*Q2AV*Q3AV/V
!		DZZ=(DLONG(M)-DTR(M))*Q3AV*Q3AV/V+DTR(M)*V+DMOL(M)
!		JcTheta(n)=JcTheta(n)-por(n)*dt*
!     +			run(dxx,dxy,dxz,dyy,dyz,dzz,cg,adjc,w1,w2,w3)
!		
!			JcTheta(n)=JcTheta(n)+por(n)*sun(dcg,adjc,w1,w2,w3)*dt
!		enddo
!		endif			
!	enddo
	return
	end
      
      
      SUBROUTINE INFLUX_tracerAdj(An,Aq,Bq1,Bq2,Cang,Dec,Eps,
     & Kfltyp,Kode,Loc,Mband,Nc,Nd,Nelem,Nnode,Nodmat,
     & Nt,P,Pvc,Q,Qvc,Q1,Q2,Rvc,Sang,Svc,X,Xvc,Y,
     & unconfined,adjc)
      use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      REAL*8 An , area , area2 ,
     &     bi ,  ca , Cang , cb , cb1 , cb2 ,
     &     cc , cc1 , cc2
      REAL*8 ci , cond11 , cond21 , cond22 , cos2 ,  
     &     e1 , e2 , eaq , eb1 , eb2 , Eps , P , pi2 , pk1 , pk2 , 
     &     Q
      REAL*8 Q1,Q2,Sang ,sin2, w1,w2 ,X , XK , xk11 , xk21 ,xk22,xmul, Y
      INTEGER i , in , j , k , Kfltyp , Kode , Loc , m , Mband ,
     &        n , Nc , Nd , Nelem , ng , Nnode , Nodmat ,  Nt , nus
     
      REAL*8 Aq , Bq1 , Bq2 , Dec , Pvc , Qvc , Rvc , Svc , Xvc
      DIMENSION An(Nnode) , Aq(Nnode,Mband) , Bq1(Nnode) , Bq2(Nnode) ,
     &          Cang(Nelem) , Dec(Nnode,Mband) , Kode(Nnode) ,
     &          Loc(Nnode) , Nc(Nnode,Mband) , Nd(Nnode) ,
     &          Nodmat(Nelem,9) , Nt(Nnode) , P(Nnode) , Pvc(Nnode) ,
     &          Q(Nnode) , Qvc(Nnode) , Q1(Nnode) , Q2(Nnode) ,
     &          Rvc(Nnode) , Sang(Nelem) , Svc(Nnode) , X(Nnode) ,
     &          Xvc(Nnode) , Y(Nnode)
 
      DIMENSION xk11(4) , xk22(4) , xk21(4) , eb1(4) , eb2(4) , eaq(4,4)
     &          , e1(4,4) , e2(4,4) , ng(4) , bi(3) , ci(3)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      ! Tracer Adjoint
      real*8 adjc(nnode)
      
      
      pi2 = 2.*3.14159            !axisymmetrical flow JY 11/16/03
      DO i = 1 , Nnode
        !Q1(i) = 0.
        !Q2(i) = 0.
        Bq1(i) = 0.
        Bq2(i) = 0.
      ENDDO
      DO j = 1 , Mband
        DO i = 1 , Nnode
          Aq(i,j) = 0.
        ENDDO
      ENDDO
      
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
C--     determine if this is a triangular or rectangular element
        nus = 4
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3
C--     initialize  EB(I) array -- BQ element matrix
C--     EAQ(I,J) array -- AQ element matrix.
        DO i = 1 , nus
C--       NG is the global node number
          ng(i) = Nodmat(n,i)
          eb1(i) = 0.
          eb2(i) = 0.
        ENDDO
        DO j = 1 , nus
          DO i = 1 , nus
            eaq(i,j) = 0.
          ENDDO
        ENDDO
C--     determine unsaturated variables for corner nodes
        sin2 = Sang(n)*Sang(n)
        cos2 = Cang(n)*Cang(n)
        DO k = 1 , nus
          i = ng(k) ! Node number
C--       determine the principal unsaturated conductivity PK11, and
C         PK22
          IF ( P(i)>=0. ) THEN
C--         if this node is saturated
            
            ! Yu-Li 2017.10.20
            ! If the domain is horizontal and the aquifer is unconfined.
            ! Hydraulic Transmissivity is the depth average from 
            ! the water table to the bottom of well screen.
            if(Kfltyp==0 .and. unconfined==1) then
                pk1 = SATK(1,m) * p(i)*adjc(i) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * p(i)*adjc(i) ! Hydraulic Transmissivity
            else
                pk1 = SATK(1,m)*adjc(i)
                pk2 = SATK(2,m)*adjc(i)
            endif
          ELSE
C--         if the node is unsaturated
            pk1 = XK(P(i),m,1)*adjc(i)
            pk2 = XK(P(i),m,2)*adjc(i)
          ENDIF
C--       determine conductivity tensor
          xk11(k) = pk1*cos2 + pk2*sin2
          xk22(k) = pk1*sin2 + pk2*cos2
          xk21(k) = (pk1 - pk2)*Sang(n)*Cang(n)
        ENDDO
 
        IF ( nus==3 ) THEN
C--       compute element matrices for triangular element using
C         centroid value
          ci(1) = X(ng(3)) - X(ng(2))
          ci(2) = X(ng(1)) - X(ng(3))
          ci(3) = X(ng(2)) - X(ng(1))
          bi(1) = Y(ng(2)) - Y(ng(3))
          bi(2) = Y(ng(3)) - Y(ng(1))
          bi(3) = Y(ng(1)) - Y(ng(2))
          xmul = 1.
C--       KFLTYP = 1 axisymmetrical flow
!	        IF(KFLTYP.EQ.1) XMUL=(X(NG(1))+X(NG(2))+X(NG(3)))/3. !*pi2
C         !add pi2 11/17/03
          area2 = ci(3)*bi(2) - ci(2)*bi(3)
C--       formulate the Bij matrix and multiply with psi to get B vector
          cond11 = xk11(1) + xk11(2) + xk11(3)
          cond21 = xk21(1) + xk21(2) + xk21(3)
          cond22 = xk22(1) + xk22(2) + xk22(3)
          cb = 2.*xmul
          DO i = 1 , 3
            DO j = 1 , 3
              eb1(i) = eb1(i) + cb*P(ng(j))
     &                 *(bi(j)*cond11 + ci(j)*cond21)
              eb2(i) = eb2(i) + cb*P(ng(j))
     &                 *(bi(j)*cond21 + ci(j)*cond22)
            ENDDO
          ENDDO
 
C--       horizontal flow skip gravity term
          IF ( Kfltyp>=1 ) THEN
C--         compute the gravity term Ci and add it to the element B
C           vector
            cc = 2.*area2*xmul
            DO i = 1 , 3
              eb1(i) = eb1(i) + cc*cond21
              eb2(i) = eb2(i) + cc*cond22
            ENDDO
          ENDIF
 
          ca = 1.5*area2
          DO i = 1 , 3
            DO j = 1 , 3
              eaq(i,j) = ca
              IF ( i==j ) eaq(i,j) = 2.*ca
            ENDDO
          ENDDO
        ELSE
 
C--       compute element matrices for rectangular element (centroid
C         values)
          w1 = X(ng(2)) - X(ng(1))
          w2 = Y(ng(3)) - Y(ng(2))
          xmul = 1.
C--       KFLTYP = 1 asymmetrical flow
!	        IF(KFLTYP.EQ.1) XMUL=.5*(X(NG(1))+X(NG(2)))*pi2 !add pi2
C         11/17/03
          area = w1*w2
C--       formulate the Bij matrix and multiply with psi to get B vector
          cb1 = 3.*w2*xmul
          cb2 = 3.*w1*xmul
          cond11 = xk11(1) + xk11(2) + xk11(3) + xk11(4)
          cond21 = xk21(1) + xk21(2) + xk21(3) + xk21(4)
          cond22 = xk22(1) + xk22(2) + xk22(3) + xk22(4)
          e1(1,1) = -2.*cb1*cond11
          e1(1,3) = cb1*cond11
          e1(2,1) = e1(1,1)
          e1(2,3) = e1(1,3)
          e1(3,3) = -e1(1,1)
          e1(4,3) = e1(3,3)
          e1(3,1) = -e1(2,3)
          e1(4,1) = -e1(1,3)
          e2(1,1) = -2.*cb2*cond21
          e2(1,2) = -cb2*cond21
          e2(2,2) = e2(1,1)
          e2(3,1) = e2(1,2)
          e2(3,2) = e2(1,1)
          e2(4,1) = e2(1,1)
          e2(2,1) = e2(1,2)
          e2(4,2) = e2(3,1)
          DO i = 1 , 4
            e1(i,2) = -e1(i,1)
            e1(i,4) = -e1(i,3)
            e2(i,3) = -e2(i,2)
            e2(i,4) = -e2(i,1)
          ENDDO
          DO i = 1 , 4
            DO j = 1 , 4
              eb1(i) = eb1(i) + (e1(i,j) + e2(i,j))*P(ng(j))
            ENDDO
          ENDDO
          e1(1,1) = -2.*cb1*cond21
          e1(1,3) = cb1*cond21
          e1(2,1) = e1(1,1)
          e1(2,3) = e1(1,3)
          e1(3,3) = -e1(1,1)
          e1(4,3) = e1(3,3)
          e1(3,1) = -e1(2,3)
          e1(4,1) = -e1(1,3)
          e2(1,1) = -2.*cb2*cond22
          e2(1,2) = -cb2*cond22
          e2(2,2) = e2(1,1)
          e2(3,1) = e2(1,2)
          e2(3,2) = e2(1,1)
          e2(4,1) = e2(1,1)
          e2(2,1) = e2(1,2)
          e2(4,2) = e2(3,1)
          DO i = 1 , 4
            e1(i,2) = -e1(i,1)
            e1(i,4) = -e1(i,3)
            e2(i,3) = -e2(i,2)
            e2(i,4) = -e2(i,1)
          ENDDO
          DO i = 1 , 4
            DO j = 1 , 4
              eb2(i) = eb2(i) + (e1(i,j) + e2(i,j))*P(ng(j))
            ENDDO
          ENDDO
C--       horizontal flow skip gravity term
          IF ( Kfltyp>=1 ) THEN
C--         compute the gravity term and add it to the element B vector
            cc1 = 9.*area*xmul*cond21
            cc2 = 9.*area*xmul*cond22
            eb1(1) = eb1(1) + cc1
            eb1(2) = eb1(2) + cc1
            eb1(3) = eb1(3) + cc1
            eb1(4) = eb1(4) + cc1
            eb2(1) = eb2(1) + cc2
            eb2(2) = eb2(2) + cc2
            eb2(3) = eb2(3) + cc2
            eb2(4) = eb2(4) + cc2
          ENDIF
          ca = 4.*area
          DO i = 1 , 4
            DO j = 1 , 4
              eaq(i,j) = 2.*ca
              IF ( i==j ) eaq(i,j) = 4.*ca
            ENDDO
          ENDDO
          eaq(1,3) = ca
          eaq(2,4) = ca
          eaq(3,1) = ca
          eaq(4,2) = ca
        ENDIF
      
        ! Form globle matrix
        DO i = 1 , nus
          in = ng(i)
          DO j = 1 , nus
            DO k = 1 , Nt(in)
              IF ( Nc(in,k)==ng(j) ) THEN
                Aq(in,k) = Aq(in,k) + eaq(i,j)
                GOTO 20
              ENDIF
            ENDDO
 20       ENDDO
          Bq1(in) = Bq1(in) - eb1(i)
          Bq2(in) = Bq2(in) - eb2(i)
        ENDDO
      ENDDO

      ! Solve AX=B
      CALL ILUCG(Aq,Dec,Bq1,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Pvc,Qvc,Rvc,
     &           Svc,Xvc,Q1,printmessage)
      CALL ILUCG(Aq,Dec,Bq2,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Pvc,Qvc,Rvc,
     &           Svc,Xvc,Q2,printmessage)
      ! Orthomin
    !  CALL ILUCG901(Aq,Bq1,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Q1)
    !  CALL ILUCG901(Aq,Bq2,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Q2)

      DO i = 1 , Nnode
        Q1(i) = Bq1(i)
        Q2(i) = Bq2(i)
C------ if the flux or unit gradient boundary, force all fluxes
C       to the direction of normal vector
	!    q(i)=sqrt(q1(i)*q1(i)+q2(i)*q2(i))
	!    if(abs(q1(i)).ge.abs(q2(i))) xq=sign(q(i),q1(i))
	!	if(abs(q1(i)).lt.abs(q2(i))) xq=sign(q(i),q2(i))
	!    q(i)=xq
        
        ! Turn off by yuli 2020.04.09
        ! Q can only stores the initial condition. 
        ! Otherwise, will assign the flux to head boundary in matrix().
    !    IF ( Kode(i)>=1 .OR. Kode(i)== - 1 ) Q(i) = -Q1(i)*COS(An(i))
    ! &       - Q2(i)*SIN(An(i))
      ! Kode = 0: inside node or prescribed flux boundary.
      !      = 1: prescribed head boundary.
      !      = 2: prescribed seepage face with initial pressure/total head boundary.
      !      = -2: prescribed seepage face with initial flux boundary.
      !      = -1: unit gradient boundary.
      ENDDO
      END SUBROUTINE
      
      
      SUBROUTINE INFLUX_tracerAdj2(An,Aq,Bq1,Bq2,Cang,Dec,Eps,
     & Kfltyp,Kode,Loc,Mband,Nc,Nd,Nelem,Nnode,Nodmat,
     & Nt,P,Pvc,Q,Qvc,Q1,Q2,Rvc,Sang,Svc,X,Xvc,Y,
     & unconfined,Te)
      use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      REAL*8 An , area , area2 ,
     &     bi ,  ca , Cang , cb , cb1 , cb2 ,
     &     cc , cc1 , cc2
      REAL*8 ci , cond11 , cond21 , cond22 , cos2 ,  
     &     e1 , e2 , eaq , eb1 , eb2 , Eps , P , pi2 , pk1 , pk2 , 
     &     Q
      REAL*8 Q1,Q2,Sang ,sin2, w1,w2 ,X , XK , xk11 , xk21 ,xk22,xmul, Y
      INTEGER i , in , j , k , Kfltyp , Kode , Loc , m , Mband ,
     &        n , Nc , Nd , Nelem , ng , Nnode , Nodmat ,  Nt , nus
     
      REAL*8 Aq , Bq1 , Bq2 , Dec , Pvc , Qvc , Rvc , Svc , Xvc
      DIMENSION An(Nnode) , Aq(Nnode,Mband) , Bq1(Nnode) , Bq2(Nnode) ,
     &          Cang(Nelem) , Dec(Nnode,Mband) , Kode(Nnode) ,
     &          Loc(Nnode) , Nc(Nnode,Mband) , Nd(Nnode) ,
     &          Nodmat(Nelem,9) , Nt(Nnode) , P(Nnode) , Pvc(Nnode) ,
     &          Q(Nnode) , Qvc(Nnode) , Q1(Nnode) , Q2(Nnode) ,
     &          Rvc(Nnode) , Sang(Nelem) , Svc(Nnode) , X(Nnode) ,
     &          Xvc(Nnode) , Y(Nnode)
 
      DIMENSION xk11(4) , xk22(4) , xk21(4) , eb1(4) , eb2(4) , eaq(4,4)
     &          , e1(4,4) , e2(4,4) , ng(4) , bi(3) , ci(3)
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 Te(nelem)
      
      
      pi2 = 2.*3.14159            !axisymmetrical flow JY 11/16/03
      DO i = 1 , Nnode
        !Q1(i) = 0.
        !Q2(i) = 0.
        Bq1(i) = 0.
        Bq2(i) = 0.
      ENDDO
      DO j = 1 , Mband
        DO i = 1 , Nnode
          Aq(i,j) = 0.
        ENDDO
      ENDDO
      
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
C--     determine if this is a triangular or rectangular element
        nus = 4
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3
C--     initialize  EB(I) array -- BQ element matrix
C--     EAQ(I,J) array -- AQ element matrix.
        DO i = 1 , nus
C--       NG is the global node number
          ng(i) = Nodmat(n,i)
          eb1(i) = 0.
          eb2(i) = 0.
        ENDDO
        DO j = 1 , nus
          DO i = 1 , nus
            eaq(i,j) = 0.
          ENDDO
        ENDDO
C--     determine unsaturated variables for corner nodes
        sin2 = Sang(n)*Sang(n)
        cos2 = Cang(n)*Cang(n)
        DO k = 1 , nus
          i = ng(k) ! Node number
C--       determine the principal unsaturated conductivity PK11, and
C         PK22
          IF ( P(i)>=0. ) THEN
C--         if this node is saturated
            
            ! Yu-Li 2017.10.20
            ! If the domain is horizontal and the aquifer is unconfined.
            ! Hydraulic Transmissivity is the depth average from 
            ! the water table to the bottom of well screen.
            if(Kfltyp==0 .and. unconfined==1) then
                pk1 = SATK(1,m) * p(i)*DLONG(m)/Te(m) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * p(i)*DLONG(m)/Te(m) ! Hydraulic Transmissivity
            else
                pk1 = SATK(1,m)*DLONG(m)/Te(m)
                pk2 = SATK(2,m)*DLONG(m)/Te(m)
            endif
          ELSE
C--         if the node is unsaturated
            pk1 = XK(P(i),m,1)*DLONG(m)/Te(m)
            pk2 = XK(P(i),m,2)*DLONG(m)/Te(m)
          ENDIF
C--       determine conductivity tensor
          xk11(k) = pk1*cos2 + pk2*sin2
          xk22(k) = pk1*sin2 + pk2*cos2
          xk21(k) = (pk1 - pk2)*Sang(n)*Cang(n)
        ENDDO
 
        IF ( nus==3 ) THEN
C--       compute element matrices for triangular element using
C         centroid value
          ci(1) = X(ng(3)) - X(ng(2))
          ci(2) = X(ng(1)) - X(ng(3))
          ci(3) = X(ng(2)) - X(ng(1))
          bi(1) = Y(ng(2)) - Y(ng(3))
          bi(2) = Y(ng(3)) - Y(ng(1))
          bi(3) = Y(ng(1)) - Y(ng(2))
          xmul = 1.
C--       KFLTYP = 1 axisymmetrical flow
!	        IF(KFLTYP.EQ.1) XMUL=(X(NG(1))+X(NG(2))+X(NG(3)))/3. !*pi2
C         !add pi2 11/17/03
          area2 = ci(3)*bi(2) - ci(2)*bi(3)
C--       formulate the Bij matrix and multiply with psi to get B vector
          cond11 = xk11(1) + xk11(2) + xk11(3)
          cond21 = xk21(1) + xk21(2) + xk21(3)
          cond22 = xk22(1) + xk22(2) + xk22(3)
          cb = 2.*xmul
          DO i = 1 , 3
            DO j = 1 , 3
              eb1(i) = eb1(i) + cb*P(ng(j))
     &                 *(bi(j)*cond11 + ci(j)*cond21)
              eb2(i) = eb2(i) + cb*P(ng(j))
     &                 *(bi(j)*cond21 + ci(j)*cond22)
            ENDDO
          ENDDO
 
C--       horizontal flow skip gravity term
          IF ( Kfltyp>=1 ) THEN
C--         compute the gravity term Ci and add it to the element B
C           vector
            cc = 2.*area2*xmul
            DO i = 1 , 3
              eb1(i) = eb1(i) + cc*cond21
              eb2(i) = eb2(i) + cc*cond22
            ENDDO
          ENDIF
 
          ca = 1.5*area2
          DO i = 1 , 3
            DO j = 1 , 3
              eaq(i,j) = ca
              IF ( i==j ) eaq(i,j) = 2.*ca
            ENDDO
          ENDDO
        ELSE
 
C--       compute element matrices for rectangular element (centroid
C         values)
          w1 = X(ng(2)) - X(ng(1))
          w2 = Y(ng(3)) - Y(ng(2))
          xmul = 1.
C--       KFLTYP = 1 asymmetrical flow
!	        IF(KFLTYP.EQ.1) XMUL=.5*(X(NG(1))+X(NG(2)))*pi2 !add pi2
C         11/17/03
          area = w1*w2
C--       formulate the Bij matrix and multiply with psi to get B vector
          cb1 = 3.*w2*xmul
          cb2 = 3.*w1*xmul
          cond11 = xk11(1) + xk11(2) + xk11(3) + xk11(4)
          cond21 = xk21(1) + xk21(2) + xk21(3) + xk21(4)
          cond22 = xk22(1) + xk22(2) + xk22(3) + xk22(4)
          e1(1,1) = -2.*cb1*cond11
          e1(1,3) = cb1*cond11
          e1(2,1) = e1(1,1)
          e1(2,3) = e1(1,3)
          e1(3,3) = -e1(1,1)
          e1(4,3) = e1(3,3)
          e1(3,1) = -e1(2,3)
          e1(4,1) = -e1(1,3)
          e2(1,1) = -2.*cb2*cond21
          e2(1,2) = -cb2*cond21
          e2(2,2) = e2(1,1)
          e2(3,1) = e2(1,2)
          e2(3,2) = e2(1,1)
          e2(4,1) = e2(1,1)
          e2(2,1) = e2(1,2)
          e2(4,2) = e2(3,1)
          DO i = 1 , 4
            e1(i,2) = -e1(i,1)
            e1(i,4) = -e1(i,3)
            e2(i,3) = -e2(i,2)
            e2(i,4) = -e2(i,1)
          ENDDO
          DO i = 1 , 4
            DO j = 1 , 4
              eb1(i) = eb1(i) + (e1(i,j) + e2(i,j))*P(ng(j))
            ENDDO
          ENDDO
          e1(1,1) = -2.*cb1*cond21
          e1(1,3) = cb1*cond21
          e1(2,1) = e1(1,1)
          e1(2,3) = e1(1,3)
          e1(3,3) = -e1(1,1)
          e1(4,3) = e1(3,3)
          e1(3,1) = -e1(2,3)
          e1(4,1) = -e1(1,3)
          e2(1,1) = -2.*cb2*cond22
          e2(1,2) = -cb2*cond22
          e2(2,2) = e2(1,1)
          e2(3,1) = e2(1,2)
          e2(3,2) = e2(1,1)
          e2(4,1) = e2(1,1)
          e2(2,1) = e2(1,2)
          e2(4,2) = e2(3,1)
          DO i = 1 , 4
            e1(i,2) = -e1(i,1)
            e1(i,4) = -e1(i,3)
            e2(i,3) = -e2(i,2)
            e2(i,4) = -e2(i,1)
          ENDDO
          DO i = 1 , 4
            DO j = 1 , 4
              eb2(i) = eb2(i) + (e1(i,j) + e2(i,j))*P(ng(j))
            ENDDO
          ENDDO
C--       horizontal flow skip gravity term
          IF ( Kfltyp>=1 ) THEN
C--         compute the gravity term and add it to the element B vector
            cc1 = 9.*area*xmul*cond21
            cc2 = 9.*area*xmul*cond22
            eb1(1) = eb1(1) + cc1
            eb1(2) = eb1(2) + cc1
            eb1(3) = eb1(3) + cc1
            eb1(4) = eb1(4) + cc1
            eb2(1) = eb2(1) + cc2
            eb2(2) = eb2(2) + cc2
            eb2(3) = eb2(3) + cc2
            eb2(4) = eb2(4) + cc2
          ENDIF
          ca = 4.*area
          DO i = 1 , 4
            DO j = 1 , 4
              eaq(i,j) = 2.*ca
              IF ( i==j ) eaq(i,j) = 4.*ca
            ENDDO
          ENDDO
          eaq(1,3) = ca
          eaq(2,4) = ca
          eaq(3,1) = ca
          eaq(4,2) = ca
        ENDIF
      
        ! Form globle matrix
        DO i = 1 , nus
          in = ng(i)
          DO j = 1 , nus
            DO k = 1 , Nt(in)
              IF ( Nc(in,k)==ng(j) ) THEN
                Aq(in,k) = Aq(in,k) + eaq(i,j)
                GOTO 20
              ENDIF
            ENDDO
 20       ENDDO
          Bq1(in) = Bq1(in) - eb1(i)
          Bq2(in) = Bq2(in) - eb2(i)
        ENDDO
      ENDDO

      ! Solve AX=B
      CALL ILUCG(Aq,Dec,Bq1,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Pvc,Qvc,Rvc,
     &           Svc,Xvc,Q1,printmessage)
      CALL ILUCG(Aq,Dec,Bq2,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Pvc,Qvc,Rvc,
     &           Svc,Xvc,Q2,printmessage)
      ! Orthomin
    !  CALL ILUCG901(Aq,Bq1,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Q1)
    !  CALL ILUCG901(Aq,Bq2,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Q2)

      DO i = 1 , Nnode
        Q1(i) = Bq1(i)
        Q2(i) = Bq2(i)
C------ if the flux or unit gradient boundary, force all fluxes
C       to the direction of normal vector
	!    q(i)=sqrt(q1(i)*q1(i)+q2(i)*q2(i))
	!    if(abs(q1(i)).ge.abs(q2(i))) xq=sign(q(i),q1(i))
	!	if(abs(q1(i)).lt.abs(q2(i))) xq=sign(q(i),q2(i))
	!    q(i)=xq
        
        ! Turn off by yuli 2020.04.09
        ! Q can only stores the initial condition. 
        ! Otherwise, will assign the flux to head boundary in matrix().
    !    IF ( Kode(i)>=1 .OR. Kode(i)== - 1 ) Q(i) = -Q1(i)*COS(An(i))
    ! &       - Q2(i)*SIN(An(i))
      ! Kode = 0: inside node or prescribed flux boundary.
      !      = 1: prescribed head boundary.
      !      = 2: prescribed seepage face with initial pressure/total head boundary.
      !      = -2: prescribed seepage face with initial flux boundary.
      !      = -1: unit gradient boundary.
      ENDDO
      END SUBROUTINE
      
      
	!this function calculate the sensitivity of concentration to 
	! water content due to diffusion
	real function run(dxx,dxy,dxz,dyy,dyz,dzz,pg,adj,w1,w2,w3)
	implicit none
	!dummy variables
	real dxx,dxy,dxz,dyy,dyz,dzz
	real pg(8), adj(8)
	real W1, W2, W3

	!local variables
	real c1,c2,c3,c4,c5,c6,c7,c8
	real F1,F2,F3,F4,F5,F6,F7,F8
	real temp
      
	c1=pg(1)
      c2=pg(2)
      c3=pg(3)
      c4=pg(4)
      c5=pg(5)
      c6=pg(6)
      c7=pg(7)
      c8=pg(8)
      F1=adj(1)
      F2=adj(2)
      F3=adj(3)
      F4=adj(4)
      F5=adj(5)
      F6=adj(6)
      F7=adj(7)
      F8=adj(8)

	run = (Dyz*(c3*F1 + 2*c4*F1 - 2*c5*F1 - 
     -       c6*F1 - c7*F1 - 2*c8*F1 + 
     -       2*c3*F2 + c4*F2 - c5*F2 - 
     -       2*c6*F2 - 2*c7*F2 - c8*F2 - 
     -       2*c3*F3 - c4*F3 + c5*F3 + 
     -       2*c6*F3 + 2*c7*F3 + c8*F3 - 
     -       c3*F4 - 2*c4*F4 + 2*c5*F4 + 
     -       c6*F4 + c7*F4 + 2*c8*F4 + 
     -       c3*F5 + 2*c4*F5 - 2*c5*F5 - 
     -       c6*F5 - c7*F5 - 2*c8*F5 + 
     -       2*c3*F6 + c4*F6 - c5*F6 - 
     -       2*c6*F6 - 2*c7*F6 - c8*F6 - 
     -       2*c3*F7 - c4*F7 + c5*F7 + 
     -       2*c6*F7 + 2*c7*F7 + c8*F7 + 
     -       c1*(2*F1 + F2 - F3 - 2*F4 + 
     -          2*F5 + F6 - F7 - 2*F8) + 
     -       c2*(F1 + 2*F2 - 2*F3 - F4 + F5 + 
     -          2*F6 - 2*F7 - F8) - c3*F8 - 
     -       2*c4*F8 + 2*c5*F8 + c6*F8 + 
     -       c7*F8 + 2*c8*F8)*w1)/24. + 
     -  (Dyz*(-(c3*F1) - 2*c4*F1 + 2*c5*F1 + 
     -       c6*F1 - c7*F1 - 2*c8*F1 - 
     -       2*c3*F2 - c4*F2 + c5*F2 + 
     -       2*c6*F2 - 2*c7*F2 - c8*F2 - 
     -       2*c3*F3 - c4*F3 + c5*F3 + 
     -       2*c6*F3 - 2*c7*F3 - c8*F3 - 
     -       c3*F4 - 2*c4*F4 + 2*c5*F4 + 
     -       c6*F4 - c7*F4 - 2*c8*F4 + 
     -       c3*F5 + 2*c4*F5 - 2*c5*F5 - 
     -       c6*F5 + c7*F5 + 2*c8*F5 + 
     -       2*c3*F6 + c4*F6 - c5*F6 - 
     -       2*c6*F6 + 2*c7*F6 + c8*F6 + 
     -       2*c3*F7 + c4*F7 - c5*F7 - 
     -       2*c6*F7 + 2*c7*F7 + c8*F7 + 
     -       c1*(2*F1 + F2 + F3 + 2*F4 - 
     -          2*F5 - F6 - F7 - 2*F8) + 
     -       c2*(F1 + 2*F2 + 2*F3 + F4 - F5 - 
     -          2*F6 - 2*F7 - F8) + 
     -       (c3 + 2*c4 - 2*c5 - c6 + c7 + 
     -          2*c8)*F8)*w1)/24. + 
     -  (Dxz*(-2*c3*F1 - 2*c4*F1 + c5*F1 + 
     -       c6*F1 - c7*F1 - c8*F1 + 
     -       2*c3*F2 + 2*c4*F2 - c5*F2 - 
     -       c6*F2 + c7*F2 + c8*F2 + 
     -       2*c3*F3 + 2*c4*F3 - c5*F3 - 
     -       c6*F3 + c7*F3 + c8*F3 - 
     -       2*c3*F4 - 2*c4*F4 + c5*F4 + 
     -       c6*F4 - c7*F4 - c8*F4 - c3*F5 - 
     -       c4*F5 + 2*c5*F5 + 2*c6*F5 - 
     -       2*c7*F5 - 2*c8*F5 + c3*F6 + 
     -       c4*F6 - 2*c5*F6 - 2*c6*F6 + 
     -       2*c7*F6 + 2*c8*F6 + c3*F7 + 
     -       c4*F7 - 2*c5*F7 - 2*c6*F7 + 
     -       2*c7*F7 + 2*c8*F7 - 
     -       (c3 + c4 - 
     -          2*(c5 + c6 - c7 - c8))*F8 + 
     -       c1*(2*F1 - 2*F2 - 2*F3 + 2*F4 + 
     -          F5 - F6 - F7 + F8) + 
     -       c2*(2*F1 - 2*F2 - 2*F3 + 2*F4 + 
     -          F5 - F6 - F7 + F8))*w2)/24. + 
     -  (Dxz*(-2*c3*F1 + 2*c4*F1 + c5*F1 - 
     -       c6*F1 - c7*F1 + c8*F1 - 
     -       2*c3*F2 + 2*c4*F2 + c5*F2 - 
     -       c6*F2 - c7*F2 + c8*F2 + 
     -       2*c3*F3 - 2*c4*F3 - c5*F3 + 
     -       c6*F3 + c7*F3 - c8*F3 + 
     -       2*c3*F4 - 2*c4*F4 - c5*F4 + 
     -       c6*F4 + c7*F4 - c8*F4 - c3*F5 + 
     -       c4*F5 + 2*c5*F5 - 2*c6*F5 - 
     -       2*c7*F5 + 2*c8*F5 - c3*F6 + 
     -       c4*F6 + 2*c5*F6 - 2*c6*F6 - 
     -       2*c7*F6 + 2*c8*F6 + c3*F7 - 
     -       c4*F7 - 2*c5*F7 + 2*c6*F7 + 
     -       2*c7*F7 - 2*c8*F7 + 
     -       c1*(2*F1 + 2*F2 - 2*F3 - 2*F4 + 
     -          F5 + F6 - F7 - F8) + 
     -       (c3 - c4 - 
     -          2*(c5 - c6 - c7 + c8))*F8 + 
     -       c2*(-2*F1 - 2*F2 + 2*F3 + 2*F4 - 
     -          F5 - F6 + F7 + F8))*w2)/24. + 
     -  (Dxy*(c3*F1 + c4*F1 - 2*c5*F1 - 
     -       2*c6*F1 - c7*F1 - c8*F1 - 
     -       c3*F2 - c4*F2 + 2*c5*F2 + 
     -       2*c6*F2 + c7*F2 + c8*F2 - 
     -       2*c3*F3 - 2*c4*F3 + c5*F3 + 
     -       c6*F3 + 2*c7*F3 + 2*c8*F3 + 
     -       2*c3*F4 + 2*c4*F4 - c5*F4 - 
     -       c6*F4 - 2*c7*F4 - 2*c8*F4 + 
     -       c3*F5 + c4*F5 - 2*c5*F5 - 
     -       2*c6*F5 - c7*F5 - c8*F5 - 
     -       c3*F6 - c4*F6 + 2*c5*F6 + 
     -       2*c6*F6 + c7*F6 + c8*F6 - 
     -       2*c3*F7 - 2*c4*F7 + c5*F7 + 
     -       c6*F7 + 2*c7*F7 + 2*c8*F7 + 
     -       (2*c3 + 2*c4 - c5 - c6 - 2*c7 - 
     -          2*c8)*F8 + 
     -       c1*(2*F1 - 2*F2 - F3 + F4 + 
     -          2*F5 - 2*F6 - F7 + F8) + 
     -       c2*(2*F1 - 2*F2 - F3 + F4 + 
     -          2*F5 - 2*F6 - F7 + F8))*w3)/
     -   24. + (Dxx*
     -     (-2*c3*F1 + 2*c4*F1 + 2*c5*F1 - 
     -       2*c6*F1 - c7*F1 + c8*F1 + 
     -       2*c3*F2 - 2*c4*F2 - 2*c5*F2 + 
     -       2*c6*F2 + c7*F2 - c8*F2 + 
     -       4*c3*F3 - 4*c4*F3 - c5*F3 + 
     -       c6*F3 + 2*c7*F3 - 2*c8*F3 - 
     -       4*c3*F4 + 4*c4*F4 + c5*F4 - 
     -       c6*F4 - 2*c7*F4 + 2*c8*F4 - 
     -       c3*F5 + c4*F5 + 4*c5*F5 - 
     -       4*c6*F5 - 2*c7*F5 + 2*c8*F5 + 
     -       c3*F6 - c4*F6 - 4*c5*F6 + 
     -       4*c6*F6 + 2*c7*F6 - 2*c8*F6 + 
     -       2*c3*F7 - 2*c4*F7 - 2*c5*F7 + 
     -       2*c6*F7 + 4*c7*F7 - 4*c8*F7 + 
     -       c2*(-4*F1 + 4*F2 + 2*F3 - 2*F4 - 
     -          2*F5 + 2*F6 + F7 - F8) - 
     -       2*(c3 - c4 - c5 + c6 + 2*c7 - 
     -          2*c8)*F8 + 
     -       c1*(4*F1 - 4*F2 - 2*F3 + 2*F4 + 
     -          2*F5 - 2*F6 - F7 + F8))*w2*w3)
     -    /(36.*W1) + 
     -  (Dxy*(2*(2*c1 - 2*c2 - c3 + c4 + 
     -          2*c5 - 2*c6 - c7 + c8)*F1 + 
     -       (-(c3*F2) + c4*F2 + 2*c5*F2 - 
     -          2*c6*F2 - c7*F2 + c8*F2 - 
     -          2*c3*F3 + 2*c4*F3 + c5*F3 - 
     -          c6*F3 - 2*c7*F3 + 2*c8*F3 - 
     -          2*c3*F4 + 2*c4*F4 + c5*F4 - 
     -          c6*F4 - 2*c7*F4 + 2*c8*F4 + 
     -          c3*F5 - c4*F5 - 2*c5*F5 + 
     -          2*c6*F5 + c7*F5 - c8*F5 + 
     -          c3*F6 - c4*F6 - 2*c5*F6 + 
     -          2*c6*F6 + c7*F6 - c8*F6 + 
     -          2*c3*F7 - 2*c4*F7 - c5*F7 + 
     -          c6*F7 + 2*c7*F7 - 2*c8*F7 + 
     -          c1*
     -           (2*F2 + F3 + F4 - 2*F5 - 
     -             2*F6 - F7 - F8) + 
     -          (2*c3 - 2*c4 - c5 + c6 + 
     -             2*c7 - 2*c8)*F8 + 
     -          c2*
     -           (-2*F2 - F3 - F4 + 2*F5 + 
     -             2*F6 + F7 + F8))*w2)*w3)/
     -   (24.*w2) + 
     -  (Dyy*(c3*F1 + 2*c4*F1 - 4*c5*F1 - 
     -       2*c6*F1 - c7*F1 - 2*c8*F1 + 
     -       2*c3*F2 + c4*F2 - 2*c5*F2 - 
     -       4*c6*F2 - 2*c7*F2 - c8*F2 + 
     -       4*c3*F3 + 2*c4*F3 - c5*F3 - 
     -       2*c6*F3 - 4*c7*F3 - 2*c8*F3 + 
     -       2*c3*F4 + 4*c4*F4 - 2*c5*F4 - 
     -       c6*F4 - 2*c7*F4 - 4*c8*F4 - 
     -       c3*F5 - 2*c4*F5 + 4*c5*F5 + 
     -       2*c6*F5 + c7*F5 + 2*c8*F5 - 
     -       2*c3*F6 - c4*F6 + 2*c5*F6 + 
     -       4*c6*F6 + 2*c7*F6 + c8*F6 - 
     -       4*c3*F7 - 2*c4*F7 + c5*F7 + 
     -       2*c6*F7 + 4*c7*F7 + 2*c8*F7 + 
     -       c1*(4*F1 + 2*F2 + F3 + 2*F4 - 
     -          4*F5 - 2*F6 - F7 - 2*F8) + 
     -       c2*(2*F1 + 4*F2 + 2*F3 + F4 - 
     -          2*F5 - 4*F6 - 2*F7 - F8) - 
     -       2*c3*F8 - 4*c4*F8 + 2*c5*F8 + 
     -       c6*F8 + 2*c7*F8 + 4*c8*F8)*w1*w3)
     -    /(36.*W2) + 
     -  (Dzz*(-2*c3*F1 - 4*c4*F1 + 2*c5*F1 + 
     -       c6*F1 - c7*F1 - 2*c8*F1 - 
     -       4*c3*F2 - 2*c4*F2 + c5*F2 + 
     -       2*c6*F2 - 2*c7*F2 - c8*F2 + 
     -       4*c3*F3 + 2*c4*F3 - c5*F3 - 
     -       2*c6*F3 + 2*c7*F3 + c8*F3 + 
     -       2*c3*F4 + 4*c4*F4 - 2*c5*F4 - 
     -       c6*F4 + c7*F4 + 2*c8*F4 - 
     -       c3*F5 - 2*c4*F5 + 4*c5*F5 + 
     -       2*c6*F5 - 2*c7*F5 - 4*c8*F5 - 
     -       2*c3*F6 - c4*F6 + 2*c5*F6 + 
     -       4*c6*F6 - 4*c7*F6 - 2*c8*F6 + 
     -       2*c3*F7 + c4*F7 - 2*c5*F7 - 
     -       4*c6*F7 + 4*c7*F7 + 2*c8*F7 + 
     -       c1*(4*F1 + 2*F2 - 2*F3 - 4*F4 + 
     -          2*F5 + F6 - F7 - 2*F8) + 
     -       c2*(2*F1 + 4*F2 - 4*F3 - 2*F4 + 
     -          F5 + 2*F6 - 2*F7 - F8) + 
     -       (c3 + 
     -          2*(c4 - 2*c5 - c6 + c7 + 2*c8)
     -          )*F8)*w1*w2)/(36.*W3)
	return
      end
      
      ! dc/dq1, dc/dq2
      subroutine VariableSatAdjoint_Tracer2(A,B,DECOMP,
     * PVEC,QVEC,RVEC,SVEC,XVEC,cang,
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
     & Q1ms,Q2ms,Q3ms,tnms,maxnhwdaet,outtim,
     & nprocs,myrank,niter,KSTDY,nus,unconfined,ModDims23,
     & cc,z,
     & ! Tracer
     & Conc,Concp,Concpn,Cs,Solflx,Kodec,Nodel,Iflag,cms,
     & Xic,Epsc,Epsv,PULSE,Angnrm,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      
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
      
      integer i,j,k,m,n,ii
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
      real*8 Q3ms(nnode,maxnhwdaet)
      character*2 typehdata
      
      ! Moisture
      real*8 tnms(nnode,maxnhwdaet)
      
      real*8 time_start,time_end
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      real*8 dt_adj(nts_inv)
      
      ! 3-D
      real*8 z(nnode),cc(nelem,3,3),Q3(nnode)
      
      ! Solute Balance
      real*8 BLC
      
      ! DNAPL
      real*8 KN
      
      ! Solute Adjoint
      integer AdjFlag,samptime,LocType
      
      ! Forward solver parallel
      integer ForParaFlag
      
      ! River
      integer, allocatable :: river(:,:),nriver(:)
      real*8, allocatable ::river_ic(:,:),S0(:,:),C0(:,:)
      integer nnriver,max_nriver
      real*8 x1,x2,y1,y2,dist,dist2,dist3,tmp
      !integer m,mm
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      ! Tracer
      integer iflag,Nodel(Nnode,64),Kodec(nnode)
      real*8 Conc(nnode),Concp(nnode),Concpn(nnode),Cs(nnode),
     & Solflx(nnode),cms(nnode,nts_inv),
     & Xic,Epsc,Epsv,PULSE,Angnrm(nnode)
      real*8 sumd,sumkd,c(nnode),ccc(nnode,nts),adjic(nnode,nts_inv),
     & adj_c(nnode,nts_inv),
     & Q1_tmp2(nnode),Q2_tmp2(nnode),Q1_tmp3(nnode),Q2_tmp3(nnode)
      real*8 Aq(Nnode,Mband),Bq1(Nnode),Bq2(Nnode)
      integer JfqMatrix,Flux123
      real*8 Jfq(nelem,3)
      real*8 Jfh_tmp1(nelem,maxnhwdaet),Jfh_tmp2(nelem,maxnhwdaet)
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number
      
      
      ! River
      open(unit=90,file='river.dat')
      read(90,*) nnriver
          
      if(allocated(nriver)) deallocate (nriver)
      allocate(nriver(nnriver))
          
      max_nriver=0
      do i=1,nnriver
          read(90,*) nriver(i)
          if(nnriver>max_nriver) max_nriver=nriver(i)
          do j=1,nriver(i)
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
          read(90,*) nriver(j)
	    ! Read data
          do i=1,nriver(j)
              read(90,*) river(i,j),river_ic(i,j),S0(i,j),C0(i,j)
          enddo
          !!! Sort the river from upstream to downstream !!!
      enddo
      close(90)
      
        if(myrank==0) then
          if(niter==0) then
              write(string,*) 'calculating transient state adjoint ',
     &                   'for stress ',kct
              CALL PRINTMESSAGE(trim(adjustl(string)))
              CALL PRINTMESSAGE_5(trim(adjustl(string)))
          endif
        endif
        
      if(fflag==1 .or. tsflag==1) then
* Transient - calculate adjoint state for transient
* nhwdata is total number of pressure head data
            
        sumd = 0.
        DO i = 1 , Nmat
          ! Yu-Li 2016.01.11 Separate material and computational grid start
          !sumd = sumd + DLONG(i) + DTR(i) + DMOL(i)
          sumd = sumd + DLONG_MatGrid(i) + DTR_MatGrid(i) 
     &                + DMOL_MatGrid(i)
          ! Yu-Li 2016.01.11 Separate material and computational grid end
        ENDDO
        sumkd = sumd + AK1 + AK2 + AK3
        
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
      
            
            
      ! dq/dk
	KSTDY=1 ! kprob==3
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
         time=1
         !call para_range(1,nhwdata,nprocs,myrank,istart,iend)
         !do i=istart,iend
         !do i=1,nhwdata
            do j=1,nnode
               p(j)=pms(j,1)
               p1(j)=0.
               Q1(j)=Q1ms(j,1)
               Q2(j)=Q2ms(j,1)
               tn(j)=tnms(j,1)
            enddo
      
            !lochdata=nint(hdata(i-1+ndb,1))  ! nint(5.7)=6.0, nint(5.3)=5.0
            !typehdata=porw(i-1+ndb)
            lochdata=noloc(i)
            kk=1
            !typehdata=porw(nob(i,kk)-1+ndb) !porw(nob(i,kk)-1+ndb) !!! Unsat. yuli test
            typehdata='q1'
            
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
    !          if(porw(i)=='q1') then
    !            call sensiJfqSteady(adj_f,nelem,nodmat,pms,
    ! &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
    ! & Q1,Q2,i,Jfh,1)
    !          elseif(porw(i)=='q2') then
    !            call sensiJfqSteady(adj_f,nelem,nodmat,pms,
    ! &			nnode,x,y,hdata,Kfltyp,nts_inv,maxnhwdata,
    ! & Q1,Q2,i,Jfh,2)
    !          endif
                
      JfqMatrix=3
      
      ! q1
      Flux123=1
      call SensiJfhSteady(nnode,nelem,JfqMatrix,nodmat,
     & kfltyp,x,y,Jfq,pms,adj_f,Flux123,nus,nts_inv)
      call dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,Kfltyp,
     & JfqMatrix,Flux123,Q1,Q2,Jfq,Flux123)
      
      ! q2
      typehdata='q2'
            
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
            
      Flux123=2
      call SensiJfhSteady(nnode,nelem,JfqMatrix,nodmat,
     & kfltyp,x,y,Jfq,pms,adj_f,Flux123,nus,nts_inv)
      call dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,Kfltyp,
     & JfqMatrix,Flux123,Q1,Q2,Jfq,Flux123)
      if(ModDims23==3) then
          
      ! q3
      typehdata='q3'
            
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
            
      Flux123=3
      call SensiJfhSteady(nnode,nelem,JfqMatrix,nodmat,
     & kfltyp,x,y,Jfq,pms,adj_f,Flux123,nus,nts_inv)
      call dqrdlnk(nelem,nodmat,nnode,x,y,LocHdata,Kfltyp,
     & JfqMatrix,Flux123,Q1,Q2,Jfq,Flux123)
      endif
            endif
            
         !enddo ! End of do i=1,nhwdata
      
    !     CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
    !     if(fflag==1) call SendInfo_r8_pms(nprocs,Jfh,nelem,
    ! & maxnhwdata,nhwdata)
    !     CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
      endif
!************************************************************      
* end of the nhwdata pressure head data loop for steady state
*************************************************************
            
            
            
            
            
            
		  do kk=1,notime(i) !!! Unsat. yuli test
                
              do j=1,nnode
                !p1(j)=0. !&& turn off
                
                  !&&
			    Concp(j)=0.0
                  Concpn(j)=0.0
			    adj_0(j)=0.0
			    cs(j)=0.0
		        solflx(j)=0.0
                
              enddo
      
      !&&
	AdjFlag=1
	!TIME=1
      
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
          !&& trun off start
          !do k=1,nfor
          !	if(toltime-fortime(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !do k=1,maxnhwdaet
          !	if(toltime-outtim(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          !&& turn off end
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
          !&&
          ! Advection
          do k=1,maxnhwdaet
          	if(toltime-outtim(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              Q1(j)=-Q1ms(j,k)
              !Q2(j)=-Q2ms(j,k)
              Q2(j)=0
              Q3(j)=-Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          
    !      !! 3d original code, need to modify.
    !		CALL MOVE(AK3,CP,C1,DT,KODEC,NELEM,NNODE,NODMAT,NODEL,Q1,Q2,Q3,
    ! *            TN,X,Y,Z,KN)
          ! Input Concp, return Concpn.
          IF(Iflag==1) then
              if(ModDims23==2) 
     & CALL MOVE2(AK3,Concp,Concpn,tdt,Kodec,Nelem,Nnode,
     & Locate,Nodel,Nodmat,Q1,Q2,Tn,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
              
          KN=0 ! DNAPL
    !      if(ModDims23==3) 
    ! & CALL MOVE_3D(Concpn,Concp,tdt,Kodec,NELEM,
    ! * NNODE,NODMAT,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN)
          if(ModDims23==3) 
     & CALL MOVE2_3D(Concpn,Concp,tdt,Kodec,NELEM,
     * NNODE,NODMAT,Locate,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          
          !Concpn=Concp
              
          ! River
          ! Track conc. of river node along the river
          do ii=1,nnriver
              do j=nriver(ii),2,-1
                  n=river(j,ii) ! River node
                  
                  tmp=sqrt(q1(n)**2+q2(n)**2) ! velocity
                  dist=tmp*tdt
                  
                  x1=x(n)
                  y1=y(n)
                  
                  ! Find nearest upstream node
                  do k=j-1,1,-1
                      m=river(k,ii) ! River node, upstream
                      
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
                      mm=river(k+1,ii)
                      dist3=sqrt((x1-x(mm))**2+(y1-y(mm))**2)
                      Concpn(n)=(Concp(m)-Concp(mm))/(dist2-dist3)*
     & (dist-dist3)+Concp(mm)
                  endif
              enddo
          enddo
          
          endif
          
          !sumkd=0 !!!
          !IF ( sumkd/nmat<1.E-4 ) THEN
          !    ! Advection dominated neglect dispersion.
          !    DO j = 1 , Nnode
          !        adj_0(j) = Concpn(j)
          !        Concp(j) = adj_0(j)
          !    ENDDO
          !ELSE
              !Solve dispersive part
          do j=1,nnode
              Q1(j)=Q1ms(j,k)
              !Q2(j)=Q2ms(j,k)
              Q2(j)=0
              Q3(j)=Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          ! Assume fully sat
          do j=1,nelem
              te(j)=0
              do k=1,nus
                  n=nodmat(j,k)
                  te(j)=te(j)+tn(n)
              enddo
              te(j)=te(j)/nus
          enddo
          
          !if(ModDims23==3) Q3(:)=Q3ms(:,k)
    !      !! 3d original code, need to modify.
    !		 call CONCNT(AK1,AK2,AK3,BLC,adj_0,CP,PULSE,CS,C1,DT,EPSC,
    ! *          KODEC,LA,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,NODMAT,
    ! *          NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,VLAMDA,X,XIC,Y,Z,KN,
    ! *          AdjFlag,lochdata,samptime,LocType)
          
            ! Input Concp,Concpn,Cs, return adj_0 and Concp.
            ! adj_0 and Concp store the same values after return.
          !!! Perfaps move src and ax=b out form the subroutine.
              if(ModDims23==2) 
     & CALL CONCNT(A,B,adj_0,Concp,Concpn,Cs,Decomp,tdt,Epsc,
     & Kfltyp,Kodec,Kprob,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,
     & Nodmat,Ntotal,Pvec,Qvec,Q1,Q2,Rvec,Solflx,Svec,Te,
     & X,Xic,Xvec,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,time)
          
          LocType=1
              if(ModDims23==3) 
     & call CONCNT_3D(A,B,BLC,adj_0,Concpn,PULSE,CS,Concp,tdt,EPSC,
     * Kodec,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,
     * NODMAT,NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,X,XIC,Y,Z,
     * KN,
     * AdjFlag,lochdata,LA,time,LocType,
     & ForParaFlag,nprocs,myrank)
          !endif
      
      !!! This is for the transient flow
      !!! Steady state Adj_c of a well will be identical. ony need to calculate the longest time
	  do j=1,nnode
		adj_c(j,la)=adj_0(j)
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
            if(toltime<0.0001*tdt) toltime=0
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
          !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,cms,ccc,adj_c,adjic,
     * dt_adj,dtmul,dtmax)
          
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          !do k=1,maxnhwdaet
          !	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          !enddo
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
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
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcf(i,nelem,nnode,nhwdata,samptime,nts,nus,dt,
    ! *              	nodmat,x,y,z,pms,pmsic,adj_f(:,0:samptime),nqs,
    ! *                    adj_c(:,0:samptime),Jcf(:,i),cms,KPROB,fflag)
			if(ModDims23==2) 
     & call SensiJqc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic,Te)
              
              ! Jfq*Jqc
              Flux123=1
              do j=1,nelem
                  Jfh_tmp1(j,ne)=Jfh(j,ne)*Jfq(j,Flux123)
              enddo
    !          if(ModDims23==3) 
    ! & 
              endif
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
!	    if (tsflag==1) then
!            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
!            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
!     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
!          endif
          else
          if(tsflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcTheta(i,nelem,nnode,nhwdata,samptime,nts,nus,
    ! *                 	  dt,nodmat,x,y,z,adj_c(:,0:samptime),
    ! *                      Jcw(:,i),cms,cmic,ThetaFlag,
    ! *					   q1s,q2s,q3s,nqs)	
              endif
          endif
          endif
          
         enddo   ! End of do kk=1,notime(i)

            
            
            
            ! q2
            
		  do kk=1,notime(i) !!! Unsat. yuli test
                
              do j=1,nnode
                !p1(j)=0. !&& turn off
                
                  !&&
			    Concp(j)=0.0
                  Concpn(j)=0.0
			    adj_0(j)=0.0
			    cs(j)=0.0
		        solflx(j)=0.0
                
              enddo
      
      !&&
	AdjFlag=1
	!TIME=1
      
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
          !&& trun off start
          !do k=1,nfor
          !	if(toltime-fortime(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    p(j)=pms(j,k)
          !enddo
          !do k=1,maxnhwdaet
          !	if(toltime-outtim(k)<0.001*dt) exit
          !enddo
          !k=k-1
          !if(k==0) k=1
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
          !&& turn off end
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
          !&&
          ! Advection
          do k=1,maxnhwdaet
          	if(toltime-outtim(k)<0.001*dt) exit
          enddo
          k=k-1
          if(k==0) k=1
          do j=1,nnode
              !Q1(j)=-Q1ms(j,k)
              Q1(j)=0
              Q2(j)=-Q2ms(j,k)
              Q3(j)=-Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          
    !      !! 3d original code, need to modify.
    !		CALL MOVE(AK3,CP,C1,DT,KODEC,NELEM,NNODE,NODMAT,NODEL,Q1,Q2,Q3,
    ! *            TN,X,Y,Z,KN)
          ! Input Concp, return Concpn.
          IF(Iflag==1) then
              if(ModDims23==2) 
     & CALL MOVE2(AK3,Concp,Concpn,tdt,Kodec,Nelem,Nnode,
     & Locate,Nodel,Nodmat,Q1,Q2,Tn,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
              
          KN=0 ! DNAPL
    !      if(ModDims23==3) 
    ! & CALL MOVE_3D(Concpn,Concp,tdt,Kodec,NELEM,
    ! * NNODE,NODMAT,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN)
          if(ModDims23==3) 
     & CALL MOVE2_3D(Concpn,Concp,tdt,Kodec,NELEM,
     * NNODE,NODMAT,Locate,NODEL,Q1,Q2,Q3,TN,X,Y,Z,KN,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
          !Concpn=Concp
              
          ! River
          ! Track conc. of river node along the river
          do ii=1,nnriver
              do j=nriver(ii),2,-1
                  n=river(j,ii) ! River node
                  
                  tmp=sqrt(q1(n)**2+q2(n)**2) ! velocity
                  dist=tmp*tdt
                  
                  x1=x(n)
                  y1=y(n)
                  
                  ! Find nearest upstream node
                  do k=j-1,1,-1
                      m=river(k,ii) ! River node, upstream
                      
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
                      mm=river(k+1,ii)
                      dist3=sqrt((x1-x(mm))**2+(y1-y(mm))**2)
                      Concpn(n)=(Concp(m)-Concp(mm))/(dist2-dist3)*
     & (dist-dist3)+Concp(mm)
                  endif
              enddo
          enddo
          
          endif
          
          !sumkd=0 !!!
          !IF ( sumkd/nmat<1.E-4 ) THEN
          !    ! Advection dominated neglect dispersion.
          !    DO j = 1 , Nnode
          !        adj_0(j) = Concpn(j)
          !        Concp(j) = adj_0(j)
          !    ENDDO
          !ELSE
              !Solve dispersive part
          do j=1,nnode
              !Q1(j)=Q1ms(j,k)
              Q1(j)=0
              Q2(j)=Q2ms(j,k)
              Q3(j)=Q3ms(j,k)
              tn(j)=tnms(j,k)
          enddo
          ! Assume fully sat
          do j=1,nelem
              te(j)=0
              do k=1,nus
                  n=nodmat(j,k)
                  te(j)=te(j)+tn(n)
              enddo
              te(j)=te(j)/nus
          enddo
          
          !if(ModDims23==3) Q3(:)=Q3ms(:,k)
    !      !! 3d original code, need to modify.
    !		 call CONCNT(AK1,AK2,AK3,BLC,adj_0,CP,PULSE,CS,C1,DT,EPSC,
    ! *          KODEC,LA,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,NODMAT,
    ! *          NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,VLAMDA,X,XIC,Y,Z,KN,
    ! *          AdjFlag,lochdata,samptime,LocType)
          
            ! Input Concp,Concpn,Cs, return adj_0 and Concp.
            ! adj_0 and Concp store the same values after return.
          !!! Perfaps move src and ax=b out form the subroutine.
              if(ModDims23==2) 
     & CALL CONCNT(A,B,adj_0,Concp,Concpn,Cs,Decomp,tdt,Epsc,
     & Kfltyp,Kodec,Kprob,Locate,Mband,Nconct,Ndiag,Nelem,Nnode,
     & Nodmat,Ntotal,Pvec,Qvec,Q1,Q2,Rvec,Solflx,Svec,Te,
     & X,Xic,Xvec,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,time)
          
          LocType=1
              if(ModDims23==3) 
     & call CONCNT_3D(A,B,BLC,adj_0,Concpn,PULSE,CS,Concp,tdt,EPSC,
     * Kodec,LOCATE,MBAND,NCONCT,NDIAG,NELEM,NNODE,
     * NODMAT,NTOTAL,Q1,Q2,Q3,SOLFLX,TE,TN,X,XIC,Y,Z,
     * KN,
     * AdjFlag,lochdata,LA,time,LocType,
     & ForParaFlag,nprocs,myrank)
          !endif
      
      !!! This is for the transient flow
      !!! Steady state Adj_c of a well will be identical. ony need to calculate the longest time
	  do j=1,nnode
		adj_c(j,la)=adj_0(j)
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
            if(toltime<0.0001*tdt) toltime=0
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
          !&&
          call sample_UnSat(otime(kk),fortime,nfor,dt,la,
     * inversetime,nnode,nts,nts_inv,ntt,cms,ccc,adj_c,adjic,
     * dt_adj,dtmul,dtmax)
          
          ne=nob(i,kk)
          
          ! Pick up Q1 and Q2
          !do k=1,maxnhwdaet
          !	if(dabs(outtim(k)-timehdata(nob(i,kk)-1+ndb))<0.001*dt) exit
          !enddo
          !do j=1,nnode
          !    Q1(j)=Q1ms(j,k)
          !    Q2(j)=Q2ms(j,k)
          !    tn(j)=tnms(j,k)
          !enddo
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
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcf(i,nelem,nnode,nhwdata,samptime,nts,nus,dt,
    ! *              	nodmat,x,y,z,pms,pmsic,adj_f(:,0:samptime),nqs,
    ! *                    adj_c(:,0:samptime),Jcf(:,i),cms,KPROB,fflag)
			if(ModDims23==2) 
     & call SensiJqc(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj,
     & ccc,adjic,Te)
              
              ! Jfq*Jqc
              Flux123=2
              do j=1,nelem
                  Jfh_tmp2(j,ne)=Jfh(j,ne)*Jfq(j,Flux123)
              enddo
    !          if(ModDims23==3) 
    ! & 
              endif
          endif
          
          ! Yu-Li 2017.10.20
          ! If the domain is horizontal and the aquifer is unconfined.
          if(Kfltyp==0 .and. unconfined==1) then
          ! Calculate Jtsh (h: Pressure head; ts: saturated waer content)
!	    if (tsflag==1) then
!            ! Jtsh, Jtsq1, Jtsq2, Jtsq, Jtsw have identical formulas.
!            call SensiJtshTransient2(ne,nelem,nnode,ntt,nts,nts_inv,nus,
!     * maxnhwdata,dt,nodmat,x,y,ppp,pmsic,adji,Jtsh,dt_adj)
!          endif
          else
          if(tsflag==1) then
              if(porw(nob(i,kk)-1+ndb)=='c') then
          !! 3d original code, need to modify.
    !			if(ModDims23==3) 
    ! & call SensiJcTheta(i,nelem,nnode,nhwdata,samptime,nts,nus,
    ! *                 	  dt,nodmat,x,y,z,adj_c(:,0:samptime),
    ! *                      Jcw(:,i),cms,cmic,ThetaFlag,
    ! *					   q1s,q2s,q3s,nqs)	
              endif
          endif
          endif
          
         enddo   ! End of do kk=1,notime(i)
      !call cpu_time(time_end)
      !write(*,*) time_end
      !write(*,*) time_end-time_start
      enddo     ! End of do i=1,nobwell



      ! Sum q1, q2
      Jfh(:,:)=Jfh_tmp1(:,:)+Jfh_tmp2(:,:)
      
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
      
      endsubroutine
      
      
      SUBROUTINE MATRIX_f2(Cang,Dt,Gr,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,Nc,Nelem,Nnode,Nodmat,Nt,Nvar,pms
     &                  ,P1,Q,Sang,X,Y,time,locfdata,unconfined,
     & cms,adjic)
      use material
	IMPLICIT NONE

      REAL*8 a , a1 , a2 ,area ,
     &     area2 ,  bi , bpsi ,  ca , ca11 ,H1,H2,H3,H4,PMS,
     &     ca21 , ca22 , Cang,avghead,DKRDH
      REAL*8 cb1 , cb2 , cb4 , cf , cf1 , cf2 , cg , ci , cmul , cond1 ,
     &     cond2 , cond21 , cos2 , cp , cpsi , cstore , cvol , da , dc ,
     &     delp
      REAL*8 df , dk11 , dk21 , dk22 , dln ,  dp , dpk1 ,
     &     dpk2 , Dt ,  el , er , f , flux , P , P1 , pc , pg
      REAL*8 ph , pi2 , pk1 , pk2 ,  ppk1 , ppk2 , Ppp , psi1 ,
     &     psi11 , psi12 , psi13 , psi2 , psi22 , psi3 , psi33 , psi4 ,
     &     psi5 , psi6 , Q
      REAL*8 Qin , qmul , qmult , qn , Qout , Qs , Qtot , rr , Sang ,
     &     SE , sin2 ,  storenow , storeprev , sum , 
     &     Vol , w1 , w2,ag
      REAL*8 wce , X , XCM , Xi1 , Xi2 , XK , xk11 , xk21 ,
     &     xk22 , xmul , Y,tmp
      INTEGER i , Iconv , Ids , in , Its , iwet , j , jn , k ,
     &        Kfltyp , Kode , Kstdy , Lump , m , Mband , n , n1 , n2 ,
     &        na,LOCFDATA
      INTEGER nb , Nc , Nelem , Nels , ng , nj , Nnode , Nodmat , nods ,
     &        ns , NSL , Nt , nus , Nvar,TIME
C*** End of declarations inserted by SPAG
 	
      REAL*8 Gl , Gr
 
      DIMENSION Cang(Nelem) , Gl(Nnode,Mband) , Gr(Nnode) , Kode(Nnode)
     &          , Nc(Nnode,Mband) ,  Nodmat(Nelem,9) ,
     &          Nt(Nnode) ,  Ppp(Nnode) , P1(Nnode) , Q(Nnode)
     &          ,  Sang(Nelem) , X(Nnode) , Y(Nnode) ,
     &          flux(Nnode),ag(4),pms(nnode)
 
      DIMENSION a(4,4) , a1(4,4) , a2(4,4) , bi(3) , ci(3) , cg(4) ,
     &          da(4,4) , dc(4) , dk11(4) , dk22(4) , dk21(4) , df(4,4)
     &          , dp(4) , el(4,4) ,  ng(4) , pg(4) , qn(4) ,
     &          er(4) , xk11(4) , xk22(4) , xk21(4)
	REAL(8), PARAMETER :: dalta = 1.d-10
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      ! Tracer
      real*8 cms(nnode),adjic(nnode),b
      
      
	pi2 = 2.*3.14159
	
	lump=1
	nvar=0
      Its=1
!      vol=0
	 !axisymmetrical flow JY 11/16/03
      DO i = 1 , Nnode
       
        !Gr(i) = 0.
        DO j = 1 , Mband
          Gl(i,j) = 0.
        ENDDO
      ENDDO
 
C---------------------------------------------------------------------
C     Element Loop
C---------------------------------------------------------------------
 
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
            
C--     determine if this is a triangular or rectangular element
        nus = 4
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3
C--     initialize ER(I) array --   Element matrix of the right-hand
C--     side EL(I,J) array -- ELement matrix of the left-hand side.
 
        DO i = 1 , nus
C--       NG is the global node number
          ng(i) = Nodmat(n,i)
          !er(i) = adjic(ng(i))
  !        f(i) = 0.
          DO j = 1 , nus
            el(i,j) = 0.
          ENDDO
        ENDDO

C--     determine unsaturated variables for corner nodes
        sin2 = Sang(n)*Sang(n)
        cos2 = Cang(n)*Cang(n)
 
        DO k = 1 , nus
          i = ng(k)
          pg(k) = Pms(i)
          cg(k) = cms(i)
C--       determine the principal unsaturated conductivity PK11, and
C--       PK22 and the moisture capacity term CG(K)
          IF ( pg(k)>=0. ) THEN
            
            ! Yu-Li 2017.10.20
            ! If the domain is horizontal and the aquifer is unconfined.
            ! Hydraulic Transmissivity is the depth average from 
            ! the water table to the bottom of well screen.
            !if(Kfltyp==0 .and. unconfined==1) then
                pk1 = SATK(1,m) * cg(k) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * cg(k) ! Hydraulic Transmissivity
            !else
            !    pk1 = SATK(1,m)
            !    pk2 = SATK(2,m)
            !endif
          ELSE
C--         if the node is unsaturated
            ! Yu-Li 2017.10.20
            ! No need to modify for the horizontal unconfined aquifer.
            ! This is because moisture capacity curve C(h) is the depth average from 
            ! the ground surface to the bottom of well screen.
            pk1 = XK(pg(k),m,1) * cg(k)
            pk2 = XK(pg(k),m,2) * cg(k)
          ENDIF
 
C--       determine conductivity tensor
          xk11(k) = pk1*cos2 + pk2*sin2
          xk22(k) = pk1*sin2 + pk2*cos2
          xk21(k) = (pk1 - pk2)*Sang(n)*Cang(n)

        ENDDO
      
 
! Compute del[K(h)*del(adj)] 
C--------------------------------TRIANGULAR ELEMENT--------------------------------------
C--     compute element matrices for triangular element (multiplied by
C       180)
        IF ( nus==3 ) THEN
          ci(1) = X(ng(3)) - X(ng(2))
          ci(2) = X(ng(1)) - X(ng(3))
          ci(3) = X(ng(2)) - X(ng(1))
          bi(1) = Y(ng(2)) - Y(ng(3))
          bi(2) = Y(ng(3)) - Y(ng(1))
          bi(3) = Y(ng(1)) - Y(ng(2))
          xmul = 1.
C--       for axisymmetric flow multiply by the radius
          IF ( Kfltyp==1 ) xmul = (X(ng(1)) + X(ng(2)) + X(ng(3)))/3*pi2
          area2 = ci(3)*bi(2) - ci(2)*bi(3)      !area2=2*area
C--       determine the sum of hydraulic conductivity values
          cond1 = xk11(1) + xk11(2) + xk11(3)
          cond2 = xk22(1) + xk22(2) + xk22(3)
          cond21 = xk21(1) + xk21(2) + xk21(3)
C--       compute the elements of the coefficient matrix, Aij
          ca = 30./area2                         !180*(Ksum/3)/2(area2)
          DO i = 1 , 3
            DO j = i , 3
              a(i,j) = ca*(cond1*bi(i)*bi(j) + cond21*(bi(i)*ci(j) + bi(
     &                 j)*ci(i)) + cond2*ci(i)*ci(j))
            ENDDO
          ENDDO
  !        IF ( Its==2 ) THEN
C--         compute the derivative of aij wrt psi at each nodes of the
C           element
   !         bpsi = ca*(bi(1)*pg(1) + bi(2)*pg(2) + bi(3)*pg(3))
   !         cpsi = ca*(ci(1)*pg(1) + ci(2)*pg(2) + ci(3)*pg(3))
   !         DO i = 1 , 3
   !           DO j = 1 , 3
   !             da(i,j) = dk11(j)*bi(i)*bpsi + dk21(j)
    ! &                    *(bi(i)*cpsi + ci(i)*bpsi) + dk22(j)*ci(i)
    ! &                    *cpsi
    !          ENDDO
    !        ENDDO
    !      ENDIF
C--       compute the gravity term Fij for vertical flow
   !       IF ( Kfltyp>=1 ) THEN
   !         cf = 30.                  !180*(1/2)*[(1/3)*Ksum21*bi+(1/3)*Ksum21*ci]
   !         DO i = 1 , 3
   !           f(i) = cf*(cond21*bi(i) + cond2*ci(i))
   !         ENDDO
   !         IF ( Its==2 ) THEN
C--           compute the derivatives of Fij wrt psi(i)
   !           DO i = 1 , 3
   !             DO j = 1 , 3
   !               df(i,j) = cf*(dk21(j)*bi(i) + dk22(j)*ci(i))
   !             ENDDO
   !           ENDDO
   !         ENDIF
   !       ENDIF
        ELSE
c--------------------------------End of Triangular Element-------------------------------
 
 
 
 
c--------------------------------RECTANGULAR ELEMENT--------------------------------------
C--       compute element matrices for rectangular element (MULTIPLY BY
C         144)
          w1 = X(ng(2)) - X(ng(1))
          w2 = Y(ng(3)) - Y(ng(2))
          xmul = 1.
C--       for axisymmetric flow multiply by the radius
          IF ( Kfltyp==1 ) xmul = .5*(X(ng(1)) + X(ng(2)))*pi2
          area = w1*w2
C--       compute the elements of the coefficient matrix, Aij
          IF (Nvar==0  ) THEN
            ca11 = 6.*w2*(xk11(1) + xk11(2) + xk11(3) + xk11(4))/w1
            ca21 = 18.*(xk21(1) + xk21(2) + xk21(3) + xk21(4))
            ca22 = 6.*w1*(xk22(1) + xk22(2) + xk22(3) + xk22(4))/w2
            a(1,1) = 2.*ca11
            a(1,2) = -a(1,1)
            a(1,3) = -ca11
            a(1,4) = ca11
            a(2,2) = a(1,1)
            a(2,3) = ca11
            a(2,4) = a(1,3)
            a(3,3) = a(1,1)
            a(3,4) = -a(3,3)
            a(4,4) = a(3,3)
            a1(1,1) = ca21
            a1(1,2) = 0.
            a1(1,3) = -ca21
            a1(1,4) = 0.
            a1(2,2) = a1(1,3)
            a1(2,3) = 0.
            a1(2,4) = ca21
            a1(3,3) = ca21
            a1(3,4) = 0.
            a1(4,4) = a1(2,2)
            a2(1,1) = 2.*ca22
            a2(1,2) = ca22
            a2(1,3) = -a2(1,2)
            a2(1,4) = -a2(1,1)
            a2(2,2) = a2(1,1)
            a2(2,3) = -a2(2,2)
            a2(2,4) = -a2(1,2)
            a2(3,3) = a2(2,2)
            a2(3,4) = ca22
            a2(4,4) = a2(1,1)
          ELSE
	           !Linear variation in K
            ca11 = 6.*w2/w1
            ca21 = 18.
            ca22 = 6.*w1/w2
            a(1,1) = ca11*(3.*xk11(1) + 3.*xk11(2) + xk11(3) + xk11(4))
            a(1,2) = -a(1,1)
            a(1,3) = -ca11*(xk11(1) + xk11(2) + xk11(3) + xk11(4))
            a(1,4) = -a(1,3)
            a(2,2) = a(1,1)
            a(2,3) = -a(1,3)
            a(2,4) = a(1,3)
            a(3,3) = ca11*(xk11(1) + xk11(2) + 3.*xk11(3) + 3.*xk11(4))
            a(3,4) = -a(3,3)
            a(4,4) = a(3,3)
 
            a1(1,1) = ca21*(8.*xk21(1) + 4.*xk21(2) + 2.*xk21(3)
     &                + 4.*xk21(4))
            a1(1,2) = -ca21*(2.*xk21(1) - 2.*xk21(2) - xk21(3) + xk21(4)
     &                )
            a1(1,3) = -ca21*(4.*xk21(1) + 5.*xk21(2) + 4.*xk21(3)
     &                + 5.*xk21(4))
            a1(1,4) = -a1(1,1) - a1(1,2) - a1(1,3)
            a1(2,2) = -ca21*(4.*xk21(1) + 8.*xk21(2) + 4.*xk21(3)
     &                + 2.*xk21(4))
            a1(2,3) = ca21*(xk21(1) + 2.*xk21(2) - 2.*xk21(3) - xk21(4))
            a1(2,4) = -a1(1,2) - a1(2,2) - a1(2,3)
            a1(3,3) = ca21*(2.*xk21(1) + 4.*xk21(2) + 8.*xk21(3)
     &                + 4.*xk21(4))
            a1(3,4) = -a1(1,3) - a1(2,3) - a1(3,3)
            a1(4,4) = -a1(1,4) - a1(2,4) - a1(3,4)
 
            a2(1,1) = ca22*(3.*xk22(1) + xk22(2) + xk22(3) + 3.*xk22(4))
            a2(1,2) = ca22*(xk22(1) + xk22(2) + xk22(3) + xk22(4))
            a2(1,3) = -a2(1,2)
            a2(1,4) = -a2(1,1)
            a2(2,2) = ca22*(xk22(1) + 3.*xk22(2) + 3.*xk22(3) + xk22(4))
            a2(2,3) = -a2(2,2)
            a2(2,4) = -a2(1,2)
            a2(3,3) = a2(2,2)
            a2(3,4) = a2(1,2)
            a2(4,4) = a2(1,1)
          ENDIF
          DO i = 1 , 4
            DO j = i , 4
              a(i,j) = a(i,j) + a1(i,j) + a2(i,j)
            ENDDO
          ENDDO
 
       ENDIF                           !End of Newton-Raphson
 

C-------------------------------------END OF RECTANGULAR ELEMENT-------------------------------------
 
      DO i = 2 , nus
        DO j = 1 , i - 1
          a(i,j) = a(j,i)
        ENDDO
      ENDDO
     
	DO j=1,NUS
        DO i=1,NUS
          el(i,j)=a(i,j)
    	    A(I,J)=0.
	  enddo
	enddo
!---------------------------------------------------------------------------------
* Now calculate the coefficient matrix for the advective part of the
* adjoint sensitivity to f equation.  The advection element matrix is 
* not symmetric.
* First average head over 8 nodes of the element.  The is the average
* over mean head at nus nodes. 
!	steady flow
	avghead=0.
      do i=1,nus
         avghead=avghead+pg(i)
      enddo
      avghead=avghead/real(nus)
* Derivative of relative conductivity wrt head, assumed to be a function
* of averaged head.
      F=satk(1,m)*dkrdh(avghead,m,1) ! if saturated, f=0.
      
      if(f/=0) then
c      print*,avghead,F,dkrdh(avghead,m,1),satk(1,m)
    !  u=w1
    !  v=w2
      H1=PG(1)
      H2=PG(2)
      H3=PG(3)
      H4=PG(4)
      
      !!! Need to be fixed. Why there's a "k" in the following (dK/dh)*d(adj)*dH integration? yu-li 2025.11.04
	! int[(dN/dx)*(dN/dx*h)*N]dsdt with s=0-2b, t=0-2a   
	!if(Kfltyp==2 .or. Kfltyp==3) then ! Should be 1 and 2? yu-li 2016.02.21 ==Need to be check==
	if(Kfltyp==1 .or. Kfltyp==2) then ! Should be 1 and 2? yu-li 2016.02.21 ==Need to be check==
	a(1,1)=f*  0.0625*k*w1*((1.*h1)/w1 - (1.*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + (1.*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - (1.*h4)/w2)*w2
	 a(1,2)=f*  0.0625*k*w1*((-1.*h1)/w1 + (1.*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(1,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	 a(1,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - (1.*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + (1.*h4)/w2)*w2
	a(2,1)=f*0.0625*k*w1*((1.*h1)/w1 - (1.*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(2,2)=f*0.0625*k*w1*((-1.*h1)/w1 + (1.*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + (1.*h2)/w2 - 
     -    (1.*h3)/w2 - (0.33333333333333337*h4)/w2)*w2
	a(2,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    (0.33333333333333337*h1)/w2 - (1.*h2)/w2 + 
     -    (1.*h3)/w2 + (0.33333333333333337*h4)/w2)*w2
	a(2,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(3,1)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(3,2)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + (1.*h2)/w2 - 
     -    (1.*h3)/w2 - (0.33333333333333337*h4)/w2)*w2
	a(3,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + (1.*h3)/w1 - 
     -    (1.*h4)/w1 - (0.33333333333333337*h1)/w2 - 
     -    (1.*h2)/w2 + (1.*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(3,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - (1.*h3)/w1 + 
     -    (1.*h4)/w1 - (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,1)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + (1.*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - (1.*h4)/w2)*w2
	a(4,2)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + (1.*h3)/w1 - 
     -    (1.*h4)/w1 - (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - (1.*h3)/w1 + 
     -    (1.*h4)/w1 - (1.*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + (1.*h4)/w2)*w2
	else
	 a(1,1)=  f*0.0625*k*w1*((1.*h1)/w1 - (1.*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - 
     -    2.6666666666666665/w2 + (1.*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - (1.*h4)/w2)*w2
	a(1,2)=f*0.0625*k*w1*((-1.*h1)/w1 + (1.*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    1.3333333333333335/w2 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(1,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    1.3333333333333335/w2 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	 a(1,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + 
     -    2.6666666666666665/w2 - (1.*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + (1.*h4)/w2)*w2
	a(2,1)=f*0.0625*k*w1*((1.*h1)/w1 - (1.*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - 
     -    1.3333333333333335/w2 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(2,2)=f*0.0625*k*w1*((-1.*h1)/w1 + (1.*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    2.6666666666666665/w2 + 
     -    (0.33333333333333337*h1)/w2 + (1.*h2)/w2 - 
     -    (1.*h3)/w2 - (0.33333333333333337*h4)/w2)*w2
	a(2,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 + 
     -    2.6666666666666665/w2 - 
     -    (0.33333333333333337*h1)/w2 - (1.*h2)/w2 + 
     -    (1.*h3)/w2 + (0.33333333333333337*h4)/w2)*w2
	a(2,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 + 
     -    1.3333333333333335/w2 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(3,1)= f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - 
     -    1.3333333333333335/w2 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(3,2)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    2.6666666666666665/w2 + 
     -    (0.33333333333333337*h1)/w2 + (1.*h2)/w2 - 
     -    (1.*h3)/w2 - (0.33333333333333337*h4)/w2)*w2
	a(3,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + (1.*h3)/w1 - 
     -    (1.*h4)/w1 + 2.6666666666666665/w2 - 
     -    (0.33333333333333337*h1)/w2 - (1.*h2)/w2 + 
     -    (1.*h3)/w2 + (0.33333333333333337*h4)/w2)*w2
	a(3,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - (1.*h3)/w1 + 
     -    (1.*h4)/w1 + 1.3333333333333335/w2 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,1)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - 
     -    (0.33333333333333337*h3)/w1 + 
     -    (0.33333333333333337*h4)/w1 - 
     -    2.6666666666666665/w2 + (1.*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - (1.*h4)/w2)*w2
	a(4,2)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + 
     -    (0.33333333333333337*h3)/w1 - 
     -    (0.33333333333333337*h4)/w1 - 
     -    1.3333333333333335/w2 + 
     -    (0.33333333333333337*h1)/w2 + 
     -    (0.33333333333333337*h2)/w2 - 
     -    (0.33333333333333337*h3)/w2 - 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,3)=f*0.0625*k*w1*((-0.33333333333333337*h1)/w1 + 
     -    (0.33333333333333337*h2)/w1 + (1.*h3)/w1 - 
     -    (1.*h4)/w1 + 1.3333333333333335/w2 - 
     -    (0.33333333333333337*h1)/w2 - 
     -    (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + 
     -    (0.33333333333333337*h4)/w2)*w2
	a(4,4)=f*0.0625*k*w1*((0.33333333333333337*h1)/w1 - 
     -    (0.33333333333333337*h2)/w1 - (1.*h3)/w1 + 
     -    (1.*h4)/w1 + 2.6666666666666665/w2 - 
     -    (1.*h1)/w2 - (0.33333333333333337*h2)/w2 + 
     -    (0.33333333333333337*h3)/w2 + (1.*h4)/w2)*w2
      endif
	
	DO J=1,NUS
        DO I=1,NUS
          el(i,j)=el(i,j)-a(i,j)
	    A(I,J)=0.
	  enddo
	enddo
	
	endif ! End of if(f/=0) then	
!---------------------------------------------------------------------------------
 
 
C--     assemble the element matrix into global matrix
 
        DO i=1,nus
          in = ng(i)
          DO j=1,nus
            jn = ng(j)
            DO k=1,Nt(in)
              IF ( Nc(in,k)==jn ) THEN
                Gl(in,k) = Gl(in,k) + el(i,j)
                             !GL left-hand side  global matrix
                GOTO 20                 !GR Right-hand side global matrix
              ENDIF
            ENDDO
 20       ENDDO
        ENDDO
 
  
      ENDDO
      
      do i=1,nnode
          b=0
          do j=1,Nt(i)
              n=Nc(i,j)
              b=b+Gl(i,j)*adjic(n)
          enddo
          Gr(i)=Gr(i)+b
      enddo
C--------------End of Element loop------------------------------------------  
      return
      ENDSUBROUTINE
      
      