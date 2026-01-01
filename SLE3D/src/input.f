
C************************************************************************
c-----------------reading time information for transient flow1
c************************************************************************
	subroutine TimeData1(DT, DTMAX ,DTMUL, TMAX,TIMKOD,MAXRED)
	implicit none
	real*8 DT, DTMAX, DTMUL, TMAX, timkod
	integer i,MAXRED
	  READ (20,*) dt
        READ (20,*) dtmax
        READ (20,*) dtmul
        READ (20,*) tmax
        READ (20,*) maxred
        READ (20,*) timkod
!      
	return
      end
      
      subroutine TimeData2(tomoDT,tomoDTMAX,tomoDTMUL,tomoTMAX,
     & tomoTIMKOD,tomoMAXRED,nctimes)
	implicit none
      
      integer tomoMAXRED(nctimes),nctimes
	real*8 tomoDT(nctimes),tomoDTMAX(nctimes),tomoDTMUL(nctimes),
     & tomoTMAX(nctimes),tomoTIMKOD(nctimes)
      
	integer i
      
      READ (20,*) (tomodt(i),i=1,nctimes)
      READ (20,*) (tomodtmax(i),i=1,nctimes)
      READ (20,*) (tomodtmul(i),i=1,nctimes)
      READ (20,*) (tomotmax(i),i=1,nctimes)
      READ (20,*) (tomomaxred(i),i=1,nctimes)
      READ (20,*) (tomotimkod(i),i=1,nctimes)
      
	return
	end   
      
      
C************************************************************************
c-----------------reading time information for transient flow
c************************************************************************
      subroutine TimeData(numtim,outtim,TMAX,TIMKOD,simtim,Mxprnt)
      implicit none
      
      integer numtim,Mxprnt
      real*8 TMAX,timkod,outtim(Mxprnt),simtim(Mxprnt)
      
      integer i
      real*8 tmp_time,tmp_outtim(Mxprnt)
        
      IF ( timkod>0. ) THEN         !Generate printout time
          numtim = tmax/timkod + .999
          DO i = 1 , numtim - 1
            Outtim(i) = i*timkod
          ENDDO
          Outtim(numtim) = tmax
          Simtim(:) = Outtim(:)
      ENDIF
      
      IF ( timkod<0. ) THEN   !Read user specified printout time from time.dat
          numtim = 1
          read(20,*) (tmp_outtim(i),i=1,-timkod)
          Outtim(1)=tmp_outtim(1)
          DO i = 2 , -timkod
              tmp_time=tmp_outtim(i)
              call sorttime(tmp_time,Outtim,numtim,Mxprnt)
          ENDDO
          !READ (20,*) Outtim(1)
          !DO i = 2 , -timkod
          !  READ (20,*) tmp_time
          !  call sorttime(tmp_time,Outtim,numtim,Mxprnt)
          !ENDDO
          IF ( Outtim(numtim)<tmax ) THEN
            numtim = numtim + 1
            Outtim(numtim) = tmax
          ENDIF
          Simtim(:) = Outtim(:)
      ENDIF
      
      if(timkod==0.) then
      !    numtim= tmax/dt + .999   ! Corrected by yu-li 2015.11.04
      !    DO i = 1 , numtim - 1    ! Corrected by yu-li 2015.11.04
      !        Outtim(i) = dt*i     ! Corrected by yu-li 2015.11.04
      !    ENDDO                    ! Corrected by yu-li 2015.11.04
      !    Outtim(numtim) = tmax    ! Corrected by yu-li 2015.11.04
          numtim = 1                ! Corrected by yu-li 2015.11.04
          Outtim(1) = tmax          ! Corrected by yu-li 2015.11.04
          Simtim(1) = Outtim(1)
      endif
      
      return
      endsubroutine TimeData
******************************************************************************
*****************************************************************************
!	read program control parameters
	subroutine InputProgControl(mreadh,mponly,linearpert,jonly,mconly,
     +           nosample,nsolver,iout,iter,lastiter,tolv,tolh,
     +           ItLoop,MaxLoop,comloop,fil,ferr,herr,werr)
      implicit none
	integer mreadh,mponly,linearpert,jonly,mconly
	integer nosample,nsolver,iout,iter,lastiter,ItLoop,MaxLoop,comloop
	real*8    tolv,tolh 
	real*8 ferr,herr,werr
	CHARACTER*64 fil
      open(unit=99,file=fil)
      !read(99,*) mreadh no syn not need
      mreadh=0
!      read(99,*) mponly   !:1 = forward; otherwise = inverse
      read(99,*) linearpert  !1 = Calculate linearized perturbation; otherwise = not calculate.
      read(99,*) jonly  !If=1, stop after calculation of sensitivity, otherwise = continue
      read(99,*) mconly  !If=1, stop after covariance calculation, otherwise = continue
      read(99,*) nosample ! If=2, printout mat.out, rdata_f.out, rdata_a.out, and rdata_n.out; otherwise = no printout.
      read(99,*) nsolver  ! Solve AX=B. If=1, use LINPACK dgefs, if=2 use Numerical Recipes dsvdcmp/dsvbksb
      read(99,*) iout     ! >=1: output x-cov between head(water content) and unsat par; (Rfh, Rfw, Rsh, ......)
                           ! >=2: output cov hh and ww; (Rhh, Rww)
                           ! >=3: output adj-f Jfh Jsh Jnh Jfw Jaw Jnw
                           ! <1: no output
      if(iout<=1) then
        iout=0
      elseif(iout==2) then
        iout=1
      elseif(iout==3) then
        iout=2
      elseif(iout>=4) then
        iout=3
      endif
      
      read(99,*) iter     !If=1, iterate for parameters estimation; otherwise = stop after cokrig calculation.
      if(iter==0) then		!! Format change yu-li
        iter=1			    !! Format change yu-li
      else              	!! Format change yu-li
        iter=0			    !! Format change yu-li
      endif			        !! Format change yu-li
      
      read(99,*) lastiter  !Number of iterations with a loop
      read(99,*) tolv      ! tol of var
      read(99,*) tolh      ! tol of h
	!read(99,*) ItLoop    !if=1, loop-iteration. Not used?			!! Format change yu-li
	read(99,*) comloop   ! SSLE or SimSLE
	read(99,*) MaxLoop   ! Stop at this number of loops. For Seq SLE.
	
      
	read(99,*) ferr       !ferr:added directly to diagonal of primary variable
	read(99,*) herr       !herr:weighting factor of stabilizer of first cut cokrig1
	read(99,*) werr       !werr:weighting factor for dynamic stabilizer cokrig2
	

      close(99)
	return
	end
***************************************************************************
***************************************************************************
!	Get the number of h data
	subroutine GetHDataNumber(maxnhwdata,filehdata,nctimes)
	implicit none
	integer maxnhwdata
	character*64 filehdata
	integer nctimes, nMeaEachPump,i,j,k
	real*8 temp
	integer status
	real*8 hdata

      
	maxnhwdata=0
	
	! Read data
	open(55,file=filehdata,status='old',err=113)
	do i=1,nctimes
		read(55,*) temp,nMeaEachPump
		maxnhwdata=maxnhwdata+nMeaEachPump*4 ! Head, fluxx, fluxy, water content
		do j=1,nMeaEachPump
			read(55,*)
		enddo
	enddo
	close(55)

113   continue
	return

	endsubroutine GetHDataNumber
************************************************************************
************************************************************************
	!read secondary data, such as head measurements
	!* First line of input file is number of conditioning times.
	!* Each conditioning time block of secondary data is preceded
	!* by time and number of secondary data.  There are nctimes blocks.
	!* lhdata(i) data location number
	!* hdata(i,1)=element (block) number    
	!* hdata(i,2)=pressure head or water content
	!* porw(i)= lower case 'p' for pressure 'w' for water content

	subroutine InputSecondaryData(fileHdata,
     *lhdata,hdata,maxnhwdata,ctimes,nhwdaet,porw,nctimes,
     *kfltyp,ihead,z,nnode,TimeHData,KPROB,tomotmax) 
      use material
	implicit none
	character*64 fileHdata
	integer maxnhwdata,nctimes,kfltyp,ihead,nnode
	integer lhdata(maxnhwdata),nhwdaet(nctimes)
	real*8 hdata(maxnhwdata,2),ctimes(nctimes),z(nnode)
	integer KPROB
	real*8 TimeHData(maxnhwdata),tomotmax(nctimes),tmax
	integer i,j,k,kk,m,n
	character*2 porw(maxnhwdata)
	character*40 observationame
      
      real*8 tmp_hdata(maxnhwdata,2),tmp_TimeHData(maxnhwdata),
     & fluxx(maxnhwdata),fluxy(maxnhwdata),
     & moisture(maxnhwdata),conc(maxnhwdata)
      integer OriginalAmount,HeadAmount(nctimes),
     & FluxxAmount(nctimes),FluxyAmount(nctimes), 
     & MoistureAmount(nctimes),concAmount(nctimes)
      
      ! Order time from small to large.
      integer ndb
      real*8 zero,ctime
      parameter(zero=1e-10)
      real*8 tmp_hdata2(maxnhwdata,2),tmp_TimeHData2(maxnhwdata),
     & fluxx2(maxnhwdata),fluxy2(maxnhwdata),
     & moisture2(maxnhwdata),conc2(maxnhwdata)
      logical found,NewTimeFlag
      
      ! Whether use this type of data or not.
      ! 1: use. 0: no use.
      integer rp,rq1,rq2,rq3,rq,rw,rc,rcq
      

	open(unit=55,file=fileHdata,status='old')
	
	! Read and order data
	i=0
      ndb=0
	do k=1,nctimes
         ! Read observed data
		read(55,*) ctimes(k),nhwdaet(k)
          if(kprob==1 .or. kprob==2) then
              do j=1,nhwdaet(k)
                  i=i+1
            read(55,*) tmp_hdata2(i,1),observationame,tmp_TimeHData2(i),
     &      tmp_hdata2(i,2),fluxx2(i),fluxy2(i),moisture2(i)!,con.,con. flux
              enddo
          elseif(kprob==3 .or. kprob==4) then
		    do j=1,nhwdaet(k)
                  i=i+1
            read(55,*) tmp_hdata2(i,1),observationame,tmp_TimeHData2(i),
     &      tmp_hdata2(i,2),fluxx2(i),fluxy2(i),moisture2(i),conc2(i)
              enddo
          endif
          
	    ! Steady state flow
	    if (KPROB.eq.1) tmp_TimeHData2(:)=1.
          
          ! Order time from small to large.
          tmp_hdata(ndb+1,1)=tmp_hdata2(ndb+1,1)
          tmp_TimeHData(ndb+1)=tmp_TimeHData2(ndb+1)
          tmp_hdata(ndb+1,2)=tmp_hdata2(ndb+1,2)
          fluxx(ndb+1)=fluxx2(ndb+1)
          fluxy(ndb+1)=fluxy2(ndb+1)
          moisture(ndb+1)=moisture2(ndb+1)
          if(kprob==3 .or. kprob==4) conc(ndb+1)=conc2(ndb+1)
		do j=ndb+2,ndb+nhwdaet(k)
              found=.true. ! NewWellFlag
              NewTimeFlag=.false.
              ctime=tmp_TimeHData2(j)
              
              if(kprob==1) goto 100
              if(ctime<zero) goto 101
              do m=ndb+1,ndb+j-1
		      if(tmp_hdata(m,1)==tmp_hdata2(j,1)) then
                  ! Same well. Order time.
                  NewTimeFlag=.true.
                  ! Same value skip.
                  if(abs(tmp_TimeHData(m)-ctime)<zero) then
                      found=.false.
                      exit
                  endif
                  ! Need insert
                  if(tmp_TimeHData(m)>ctime) then
                      found=.false.
                      ! Relocate time>ctime
                      do n=j,m,-1
                          tmp_hdata(n+1,1)=tmp_hdata(n,1)
                          tmp_TimeHData(n+1)=tmp_TimeHData(n)
                          tmp_hdata(n+1,2)=tmp_hdata(n,2)
                          fluxx(n+1)=fluxx(n)
                          fluxy(n+1)=fluxy(n)
                          moisture(n+1)=moisture(n)
                          if(kprob==3 .or. kprob==4) conc(n+1)=conc(n)
                      enddo
                      tmp_hdata(m,1)=tmp_hdata2(j,1)
                      tmp_TimeHData(m)=ctime
                      !tmp_TimeHData(m)=tmp_TimeHData2(j)
                      tmp_hdata(m,2)=tmp_hdata2(j,2)
                      fluxx(m)=fluxx2(j)
                      fluxy(m)=fluxy2(j)
                      moisture(m)=moisture2(j)
                      if(kprob==3 .or. kprob==4) conc(m)=conc2(j)
                      exit
                  endif
                else
                    if(NewTimeFlag) then
                      ! Same well. Order time.
                      NewTimeFlag=.false.
                      ! Put at the end of the well.
                      found=.false.
                      ! Relocate other wells behine the insert point.
                      do n=j,m,-1
                          tmp_hdata(n+1,1)=tmp_hdata(n,1)
                          tmp_TimeHData(n+1)=tmp_TimeHData(n)
                          tmp_hdata(n+1,2)=tmp_hdata(n,2)
                          fluxx(n+1)=fluxx(n)
                          fluxy(n+1)=fluxy(n)
                          moisture(n+1)=moisture(n)
                          if(kprob==3 .or. kprob==4) conc(n+1)=conc(n)
                      enddo
                      tmp_hdata(m,1)=tmp_hdata2(j,1)
                      tmp_TimeHData(m)=ctime
                      !tmp_TimeHData(m)=tmp_TimeHData2(j)
                      tmp_hdata(m,2)=tmp_hdata2(j,2)
                      fluxx(m)=fluxx2(j)
                      fluxy(m)=fluxy2(j)
                      moisture(m)=moisture2(j)
                      if(kprob==3 .or. kprob==4) conc(m)=conc2(j)
                      
                      exit
                    endif
                endif
              enddo
              ! New well.
              ! Not inserted, put at the end.
100           continue
              if(found) then
                  tmp_hdata(j,1)=tmp_hdata2(j,1)
                  tmp_TimeHData(j)=ctime
                  !tmp_TimeHData(j)=tmp_TimeHData2(j)
                  tmp_hdata(j,2)=tmp_hdata2(j,2)
                  fluxx(j)=fluxx2(j)
                  fluxy(j)=fluxy2(j)
                  moisture(j)=moisture2(j)
                  if(kprob==3 .or. kprob==4) conc(j)=conc2(j)
              endif
101           continue
          enddo
          
          ndb=ndb+nhwdaet(k)
      enddo
      
      ! hdata(:,2) data type order
      ! stress 1  head
      !           fluxx
      !           fluxy
      !           moisture
      ! stress 2  head
      !           fluxx
      !           fluxy
      !           moisture
      ! 
      
      ! Whether use this type of data or not.
      ! 1: use. 0: no use.
      open(777,file='function.dat')
      read(777,*) 
      read(777,*) 
      read(777,*) 
      read(777,*) 
      read(777,*) rp,rq1,rq2,rq3,rq,rw,rc,rcq
      close(777)
      
      OriginalAmount=maxnhwdata/4
      ! Total/Pressure Head
      i=0
      kk=0
	do k=1,nctimes
          tmax=tomotmax(k)
        do j=kk+1,kk+nhwdaet(k)
          if(rp==1 .and. tmp_TimeHData(j)<=tmax) then
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = tmp_hdata(j,2)
              porw(i) = 'p'
          endif
        enddo
        HeadAmount(k) = i
      
      ! Fluxx
        do j=kk+1,kk+nhwdaet(k)
          if(rq1==1 .and. tmp_TimeHData(j)<=tmax) then
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = fluxx(j)
              porw(i) = 'q1'
          endif
        enddo
        FluxxAmount(k) = i! - HeadAmount(k)
      
      ! Fluxy
        do j=kk+1,kk+nhwdaet(k)
          if(rq2==1 .and. tmp_TimeHData(j)<=tmax) then
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = fluxy(j)
              porw(i) = 'q2' ! q is vector in y direction
          endif
        enddo
        FluxyAmount(k) = i! - FluxxAmount(k)
      
      ! Flux
        do j=kk+1,kk+nhwdaet(k)
          if(rq==1 .and. tmp_TimeHData(j)<=tmax) then
              if(fluxx(j)<999) then !~
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = sqrt(fluxx(j)**2+fluxy(j)**2)
              porw(i) = 'q' ! q is scalar
              endif !~
          endif
        enddo
        FluxxAmount(k) = i! - HeadAmount(k)
      
      ! Moisture/Water Content
        do j=kk+1,kk+nhwdaet(k)
          if(rw==1 .and. tmp_TimeHData(j)<=tmax) then ! .or. moisture(j)<2) then
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = moisture(j)
              porw(i) = 'w' ! Moisture/Water content
          endif
        enddo
        MoistureAmount(k) = i! - FluxyAmount(k)
      
      ! Concentration
        if(kprob==3 .or. kprob==4) then
        do j=kk+1,kk+nhwdaet(k)
          if(rc==1 .and. tmp_TimeHData(j)<=tmax) then ! .or. moisture(j)<2) then
              i=i+1
              lhdata(i) = tmp_hdata(j,1)
              hdata(i,1) = tmp_hdata(j,1)
              TimeHData(i) = tmp_TimeHData(j)
              
              hdata(i,2) = conc(j)
              porw(i) = 'c' ! Moisture/Water content
          endif
        enddo
        ConcAmount(k) = i! - FluxyAmount(k)
        endif
        
        
        kk=kk+nhwdaet(k)
      enddo ! End of do k=1,nctimes
      
      maxnhwdata = i
      
      ! Calculate number of measurement in each stress.
      if(kprob==1 .or. kprob==2) then
          do k=1,1
              nhwdaet(k) = MoistureAmount(k)
          enddo
          do k=2,nctimes
              nhwdaet(k) = MoistureAmount(k) - MoistureAmount(k-1)
          enddo
      elseif(kprob==3 .or. kprob==4) then
          do k=1,1
              nhwdaet(k) = ConcAmount(k)
          enddo
          do k=2,nctimes
              nhwdaet(k) = ConcAmount(k) - ConcAmount(k-1)
          enddo
      endif
      
      ! Change from total head to pressure head.
      if(ERTflag/=1) then
      if(kfltyp/=0) then
        do k=1,1
		do i=1,HeadAmount(k)
			j=hdata(i,1)
			hdata(i,2)=hdata(i,2)-ihead*z(j)
	    enddo
	  enddo	
        do k=2,nctimes
		do i=MoistureAmount(k-1)+1,HeadAmount(k)
			j=hdata(i,1)
			hdata(i,2)=hdata(i,2)-ihead*z(j)
	    enddo
	  enddo		
	endif
	endif
      
	! Steady state flow
	!if (KPROB.eq.1) timeHdata(:)=1.


	close(55)
	
	return
	endsubroutine InputSecondaryData
*************************************************************************
*************************************************************************
	!read tomography data
	subroutine InputTomoData(TomoNcelsrc,
     * TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,nctimes,
     * nsourc,Tomotracstarttime,tomotracendtime,pulse,max_nsourc)
	implicit none
	integer nctimes,nsourc(nctimes),max_nsourc  !yu-li nsourc 2015.11.03
	real*8 pulse
	integer maxnd,maxct
	parameter(maxnd=20000,maxct=10)
	integer TomoNcelsrc(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
	real*8 TomoQcsrc(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
      real*8 TomoCcsrc(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
      real*8 tomostarttime(nctimes,max_nsourc) ! yu-li change maxct to max_nsourc 2015.10.06
      real*8 tomoendtime(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
      real*8 Tomotracstarttime(nctimes,max_nsourc)! yu-li change maxct to max_nsourc 2015.10.06
      real*8 tomotracendtime(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
	character*64 tomopumpname(nctimes,max_nsourc)  ! yu-li change maxct to max_nsourc 2015.10.06
	integer i,j
      real*8 temp
      
      
	READ (19,*) pulse ! Not used in the program?
	do i=1,nctimes
		!read source and sink data
          READ (19,*) nsourc(i)    !yu-li nsourc 2015.11.03       
	    do j=1,nsourc(i)         !yu-li nsourc 2015.11.03
			read (19,*) TomoNcelsrc(i,j),TomoQcsrc(i,j),TomoCcsrc(i,j),
     *     tomostarttime(i,j),tomoendtime(i,j),
     &     Tomotracstarttime(i,j),tomotracendtime(i,j),
     &     tomopumpname(i,j)
        !TomoNcelsrc(i,j): Node number of source.
        !TomoQcsrc(i,j): Pumping rate, positive number means injection wells and negative values mean pumping wells.
        !TomoCcsrc: Concentration
        !tomostarttime(i,j): Start time of pumping.
        !tomoendtime(i,j): End time of pumping.
        !tomotracstime(i,j): Start time of tracer.            
        !tomotracetime(i,j): End time of tracer.
        !tomopumpname(i,j): Well name.
		  enddo
		  do j=(nsourc(i)+1),max_nsourc !yu-li nsourc 2015.11.03
		    TomoNcelsrc(i,j) = 1
		    TomoQcsrc(i,j) = 0
		    TomoCcsrc(i,j) = 0
            tomostarttime(i,j) = 0
            tomoendtime(i,j) = 0
            Tomotracstarttime(i,j) = 0
            tomotracendtime(i,j) = 0
            !tomopumpname(i,j) = 0
		  enddo
      enddo
      close(19)
      
      
	return
	end subroutine InputTomoData
******************************************************************************
******************************************************************************
	subroutine InputHardData(fileFdata,nnode,
     & Nmat,NodMatMat,x,y,z,ModDims23,
     & fflag,nfdata,lfdata,fdata,
     & sflag,nsdata,lsdata,sdata,
     & aflag,nadata,ladata,adata,
     & nflag,nndata,lndata,vndata,
     & tsflag,ntsdata,ltsdata,tsdata,
     & trflag,ntrdata,ltrdata,trdata)
      use material
      implicit none
      
      character*64 fileFdata
      integer maxnd
	parameter (maxnd=20000)
	
	integer nnode,Nmat,NodMatMat(nmat,9)
	real*8 x(nnode),y(nnode),z(nnode)
	
      integer fflag,sflag,aflag,nflag,tsflag,trflag
	integer nHardData
	real*8 HardData(maxnd,17)
	
	real*8,allocatable :: Hardxy(:,:)
	
	integer nfdata,nsdata,nadata,nndata,ntsdata,ntrdata
	real*8 fdata(maxnd,2),sdata(maxnd,2),adata(maxnd,2),vndata(maxnd,2),
     & tsdata(maxnd,2),trdata(maxnd,2)
	integer lfdata(maxnd),lsdata(maxnd),ladata(maxnd),lndata(maxnd),
     & ltsdata(maxnd),ltrdata(maxnd)
      
	integer i,m,n
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23

     
	open(46,file=fileFdata,status='old')
	read(46,*) nHardData  !number of f data
	
	! x, y, Kx, Ky, n, Ss, £\x, £]x, £\y, £]y, £\m, £]m, theta_s, theta_r, Dl, Dt, Dm, rtho_b
      if(allocated(Hardxy)) deallocate (Hardxy)
	allocate(Hardxy(maxnd,3))
      if(ModDims23==2) then
          do i=1,nHardData
              read(46,*) Hardxy(i,1),Hardxy(i,2),
     &   HardData(i,2),HardData(i,3),HardData(i,4),HardData(i,5),
     &   HardData(i,6),HardData(i,7),HardData(i,8),HardData(i,9),
     &   HardData(i,10),HardData(i,11),HardData(i,12),HardData(i,13),
     &   HardData(i,14),HardData(i,15),HardData(i,16),HardData(i,17)
          enddo
      else
          do i=1,nHardData
              read(46,*) Hardxy(i,1),Hardxy(i,2),Hardxy(i,3),
     &   HardData(i,2),HardData(i,3),HardData(i,4),HardData(i,5),
     &   HardData(i,6),HardData(i,7),HardData(i,8),HardData(i,9),
     &   HardData(i,10),HardData(i,11),HardData(i,12),HardData(i,13),
     &   HardData(i,14),HardData(i,15),HardData(i,16),HardData(i,17)
          enddo
      endif
      close(46)
      
      ! Convert x and y to material element number.
      if(ModDims23==2) then
      do m=1,nHardData
        do n=1,Nmat
           if(Hardxy(m,1)<=x(NodMatMat(n,3)) .and. 
     &        Hardxy(m,2)<=y(NodMatMat(n,3))) then
                HardData(m,1) = n
                exit
           endif
        enddo
      enddo
      else
      do m=1,nHardData
        do n=1,Nmat
           if(Hardxy(m,1)<=x(NodMatMat(n,3)) .and. 
     &        Hardxy(m,2)<=y(NodMatMat(n,3)) .and. 
     &        Hardxy(m,3)<=z(NodMatMat(n,3))) then
                HardData(m,1) = n
                exit
           endif
        enddo
      enddo
      endif
      
      ! Kx
      nfdata = nHardData
      do m=1,nHardData
          if(HardData(m,2)<100000) then
              lfdata(m) = HardData(m,1)
        ! lfdata is element (block) number. Location of f data.
              fdata(m,1) = HardData(m,1)
              fdata(m,2) = HardData(m,2)
        !fdata(:,1):element (block) number
        !fdata(:,2):Perturbation of conductivity data value,f = lnK-lnF = lnK-ln(meanK)
          else
              nfdata = nfdata - 1
          endif
      enddo
      
      ! Ky
      ! = nHardData
      ! = HardData(:,1)
      ! = HardData(:,1)
      ! = HardData(:,3)
      
	! Ss
	nsdata = nHardData
      do m=1,nHardData
          if(HardData(m,5)<998) then
              lsdata(m) = HardData(m,1)
              sdata(m,1) = HardData(m,1)
              sdata(m,2) = HardData(m,5)
          else
              nsdata = nsdata - 1
          endif
      enddo
      
      ! Van Genuchten-Mualem unsat. curve parameter alpha
	nadata = nHardData
	!nadata = 0 ! Unsat. inversion isn't implement in VSAFT2. Please use VSAFT3.
      do m=1,nHardData
          if(HardData(m,6)<998) then
              ladata(m) = HardData(m,1)
              adata(m,1) = HardData(m,1)
              adata(m,2) = HardData(m,6)
          else
              nadata = nadata - 1
          endif
      enddo
      !adata(:,2) = HardData(:,8)
      !adata(:,2) = HardData(:,10)
      
      ! Van Genuchten-Mualem unsat. curve parameter n
	nndata = nHardData
	!nndata = 0 ! Unsat. inversion isn't implement in VSAFT2. Please use VSAFT3.
      do m=1,nHardData
        if(idm_matgrid(HardData(m,1))==1) then
          if(HardData(m,7)<998) then
              lndata(m) = HardData(m,1)
              vndata(m,1) = HardData(m,1)
              vndata(m,2) = HardData(m,7)
          else
              nndata = nndata - 1
          endif
        else
          if(HardData(m,10)<998) then
              lndata(m) = HardData(m,1)
              vndata(m,1) = HardData(m,1)
              vndata(m,2) = HardData(m,10)
          else
              nndata = nndata - 1
          endif
        endif
      enddo
      !vndata(:,2) = HardData(:,9)
      !vndata(:,2) = HardData(:,11)
      
      ! theta s, saturated water content
	ntsdata = nHardData
	!ntsdata = 0 ! Unsat. inversion isn't implement in VSAFT2. Please use VSAFT3.
      do m=1,nHardData
          if(HardData(m,12)<998) then
              ltsdata(m) = HardData(m,1)
              tsdata(m,1) = HardData(m,1)
              tsdata(m,2) = HardData(m,12)
          else
              ntsdata = ntsdata - 1
          endif
      enddo
      
      ! theta r, residual water content
	ntrdata = nHardData
	!ntrdata = 0 ! Unsat. inversion isn't implement in VSAFT2. Please use VSAFT3.
      do m=1,nHardData
          if(HardData(m,13)<998) then
              ltrdata(m) = HardData(m,1)
              trdata(m,1) = HardData(m,1)
              trdata(m,2) = HardData(m,13)
          else
              ntrdata = ntrdata - 1
          endif
      enddo
      
      if(fflag==0) nfdata=0
      if(sflag==0) nsdata=0
      if(aflag==0) nadata=0
      if(nflag==0) nndata=0
      if(tsflag==0) ntsdata=0
      if(trflag==0) ntrdata=0
      
      return
      end subroutine InputHardData
!--------------------------------------------------------------
C***********************************************************************
C-- Subroutine to read in nodal point information
C***********************************************************************
 
      SUBROUTINE NODDAT(Angnrm,Concp,Ihead,Kfltyp,Kode,Kodec,Nbndry,
     &    Nconc,Nnode,Nodb,Nout,P,P1,Q,Solflx,X,Y,z,pmsic,printmessage,
     &       q_seepage_bc,cmsic,ModDims23)

      IMPLICIT NONE
      EXTERNAL :: printmessage
	  
!*--********************************************************************
!A OUTPUT - ANGNRM
!A OUTPUT - CONCP
!A INPUT  - IHEAD
!A INPUT  - KFLTYP
!A OUTPUT - KODE
!A OUTPUT - KODEC
!A INPUT  - NBNDRY
!A INPUT  - NCONC
!A INPUT  - NNODE
!A OUTPUT - NODB
!A INPUT  - NOUT
!A OUTPUT - P
!A OUTPUT - P1
!A OUTPUT - Q
!A OUTPUT - SOLFLX
!A OUTPUT - X
!A OUTPUT - Y
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       PRINTMESSAGE
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  DC       DENO     DP       DX       DY       I
!             IDUM     INC      J        L        MORE     N
!             NDIF     NEXT     NPR      NUM      RETLOG   STRING
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      REAL*8 Angnrm , Concp , dc , deno , dp , dx , dy , P , P1 ,
     &     Q , Solflx , X , Y,z(nnode),x1,x2,x3,x4,pmsic
      INTEGER i , idum , Ihead , inc , j , Kfltyp , Kode , Kodec , l ,
     &        more , n , Nbndry , Nconc , ndif ,nbcn,
     &        next , Nnode , Nodb , Nout , npr,nn, nbdc,found
      INTEGER num
      real*8 q_seepage_bc(Nnode)	! Seepage face bc 2015.10.09
      real*8 cmsic(nnode)
C*** End of declarations inserted by SPAG
	!modified by Jianwei Xiang for input bc.dat
      DIMENSION Angnrm(Nnode) , Concp(Nconc) , Kode(Nnode) ,nbdc(Nnode),
     &          Kodec(Nconc) , Nodb(Nbndry) , P(Nnode) , P1(Nnode) ,
     &       Q(Nnode),Solflx(Nconc),X(Nnode),Y(Nnode),pmsic(nnode)
	REAL(8), PARAMETER :: dalta = 1.d-10

      CHARACTER*128 string
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      IF ( Nconc==1 .AND. Nout==1 ) WRITE (11,1101)
      IF ( Nconc/=1 .AND. Nout==1 ) WRITE (11,1102)
      npr = 0
      l = 0
	
 100  CONTINUE
      l = l + 1
	
      if(ModDims23==2) then
          IF ( Nconc==1 ) READ (13,*) n,X(n),Y(n),x1         !flow equation	
          IF ( Nconc/=1 ) READ (13,*) n,X(n),Y(n),x1,x3,x4   !transport equation
          if(Kfltyp/=0) z(n)=Y(n)
	else
          IF ( Nconc==1 ) READ (13,*) n,X(n),Y(n),z(n),x1         !flow equation	
          IF ( Nconc/=1 ) READ (13,*) n,X(n),Y(n),z(n),x1,x3,x4   !transport equation
      endif
      
			
	p1(n)=x1 ! initial condition: presssure head or total head
			
	!q(n)=x2 ! initial condition: flux			!! Format change yu-li
	q(n)=0 ! initial condition: flux			!! Format change yu-li
	if(nconc>1)	then
	  concp(n)=x3 ! initial condition: concerntration
        solflx(n)=x4 ! initial condition: concertration flux
	endif
	
      IF ( Kfltyp/=0 ) P1(n) = P1(n) - Ihead*z(n) ! vertical flow, Y denotes elevation, change total head to pressure head
      IF ( n<l ) THEN
        WRITE (string,1103) n
        CALL PRINTMESSAGE(string)
	
c	      WRITE(*,1103) N
        return
      ELSEIF ( n/=l ) THEN    !if you don't define the nodes for FEM, the following code will create nodes for FEM
        deno = n - l + 1         ! l denotes n's adjanct node, pr=previous node
        dx = (X(n) - X(npr))/deno
        dy = (Y(n) - Y(npr))/deno
        dp = (P1(n) - P1(npr))/deno
        IF ( Nconc/=1 ) dc = (Concp(n) - Concp(npr))/deno
 150    CONTINUE
        X(l) = X(l - 1) + dx
        Y(l) = Y(l - 1) + dy
        P1(l) = P1(l - 1) + dp
        IF ( Nconc/=1 ) Concp(l) = Concp(l - 1) + dc
        Q(l) = Q(l - 1)
        IF ( Nconc/=1 ) Solflx(l) = Solflx(l - 1)
        l = l + 1
        IF ( l<n ) GOTO 150
      ENDIF
      npr = n
      IF ( l<Nnode ) GOTO 100
      i = 0
      DO n = 1 , Nnode
        IF ( Nconc==1 .AND. Nout==1 ) WRITE (11,1104) n , X(n) , Y(n) ,
     &       P1(n) , Q(n)
        IF ( Nconc/=1 .AND. Nout==1 ) WRITE (11,1104) n , X(n) , Y(n) ,
     &       P1(n) , Q(n) , Concp(n) , Solflx(n)
        P(n) = P1(n)
      ENDDO
      
      !******************************************
      ! BC type
      !******************************************
      DO i = 1 , Nnode
        Kode(i) = 0
        IF ( Nconc/=1 ) Kodec(i) = 0
        Angnrm(i) = 0.
      ENDDO
      num = 0
 200  CONTINUE
      num = num + 1
      IF ( num>Nbndry ) THEN
        IF ( Nconc==1 .AND. Nout==1 ) WRITE (11,1105)
        IF ( Nconc/=1 .AND. Nout==1 ) WRITE (11,1106)
        DO i = 1 , Nbndry
          j = Nodb(i)
          IF ( Nconc==1 .AND. Nout==1 ) WRITE (11,1107) j , Kode(j) ,
     &         Angnrm(j)
          IF ( Nconc/=1 .AND. Nout==1 ) WRITE (11,1108) j , Kode(j) ,
     &         Kodec(j) , Angnrm(j)
          Angnrm(j) = Angnrm(j)*0.017453293     ! the angle is for coordinate transformation
        ENDDO
	
     
99001   FORMAT (16I5)
 1101   FORMAT (////,' NODAL POINT INFORMATION',//,2X,'  NODE NO.',7X,
     &          'X,R',12X,'Y,Z',11X,'.PSI.',12X,'Q',/)
 1102   FORMAT (////,' NODAL POINT INFORMATION',//,2X,'  NODE NO.',7X,
     &          'X,R',12X,'Y,Z',11X,'.PSI.',12X,'Q',11X,'CONC',11X,
     &          'FLUX',/)
 1103   FORMAT (' ERROR IN NPIN AT N=',I6)
 1104   FORMAT (I10,6E15.6)
 1105   FORMAT (///,' BOUNDARY NODE INFORMATION',//,5X,'NODE',5X,'CODE',
     &          5X,'NORMAL ANGLE')
 1106   FORMAT (///,' BOUNDARY NODE INFORMATION',//,5X,'NODE',5X,'CODE',
     &          5X,'CODEC',5X,'NORMAL ANGLE')
 1107   FORMAT (2X,I6,4X,I6,7X,E10.3)
 1108   FORMAT (2X,I6,4X,I6,5X,I6,7X,E10.3)
 1201   FORMAT (I10,7E10.3)
 1202   FORMAT (I10,2I5,2I10,E10.3)
       !Set up the nodes on the boundary
      ELSE
        IF ( Nconc==1 ) READ (16,*) n , Kode(n) , idum , inc , next ,
     &                              Angnrm(n)
        IF ( Nconc/=1 ) READ (16,*) n , Kode(n) , Kodec(n) , inc ,
     &                              next , Angnrm(n)
 
        Nodb(num) = n
        IF ( inc/=0 ) THEN
          ndif = next - n
          more = ndif/inc
          IF ( inc*more/=ndif ) THEN
            CALL PRINTMESSAGE(' ERROR IN BOUNDARY DATA')
	
c	          WRITE(*,*) ' ERROR IN BOUNDARY DATA'
            return
          ENDIF
          DO i = 1 , more
            Nodb(num + i) = Nodb(num + i - 1) + inc
            Kode(Nodb(num + i)) = Kode(n)
            IF ( Nconc/=1 ) Kodec(Nodb(num + i)) = Kodec(n)
            Angnrm(Nodb(num + i)) = Angnrm(n)
          ENDDO
          num = num + more
          IF ( num>Nbndry ) THEN
            CALL PRINTMESSAGE(' ERROR IN BOUNDARY DATA')
	
c	          WRITE(*,*) ' ERROR IN BOUNDARY DATA'
            return
          ENDIF
        ENDIF
        GOTO 200
      ENDIF
      close(16)
      
      !******************************************
      ! BC value
      !******************************************
      read(22,*) nbcn
	do i=1,nbcn
	    read(22,*) nn,x1,x2,x3,x4
          nbdc(i)=nn
		
	! Seepage face bc 2015.10.09 start
	    if(Kode(nn)>=1)  then
	      if(kode(nn) .eq. 2) q_seepage_bc(nn)=0 ! if choose head seepage, initial seepage flux will be treated as zero.
	!if(Kode(nn)==1)  then
	! Seepage face bc 2015.10.09 end
	      IF ( Kfltyp/=0 ) then
	        p1(nn)=x1  - Ihead*z(nn) ! vertical flow, use pressure head
	      else
	        p1(nn)=x1
	      endif
	    endif
	    ! Seepage face bc 2015.10.09 start
	    if(kode(nn)==0 .or. kode(nn)==-2)	q(nn)=x2
	    if(kode(nn) .eq. -2) q_seepage_bc(nn)=x2
	    !if(kode(nn)==0)	q(nn)=x2
	    ! Seepage face bc 2015.10.09 end
          if(nconc>1)	then
	        if(Kodec(nn)==1) concp(nn)=x3
	        if(kodec(nn)==0) solflx(nn)=x4
          endif
      enddo
      close(22)
      
      !******************************************
      do j=1,nnode
         pmsic(j)=p1(j)
      enddo
      if(nconc>1)	then
        do j=1,nnode
          cmsic(j)=concp(j)
        enddo
      endif
      
      return
      END SUBROUTINE NODDAT
!*==elmdat.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- this subroutine reads element information and interpolates the
C-- element information for the elements omitted in the input
C***********************************************************************
 
      SUBROUTINE ELMDAT(Cang,Nelem,Nodmat,Nout,Sang,NodMatMat,nmat,cc,
     & ModDims23)
      IMPLICIT NONE
!*--********************************************************************
!A OUTPUT - CANG
!A INPUT  - NELEM
!A OUTPUT - NODMAT
!A INPUT  - NOUT
!A OUTPUT - SANG
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  DUMMY    I        J        N        NDIF     NOLD
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG
	  
      REAL*8 Cang , dummy , Sang
      INTEGER i , j , n , ndif , Nelem , Nodmat , nold , Nout
      integer nmat,NodMatMat(nmat,9)
	real*8 cc(nelem,3,3),BB
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23

C*** End of declarations inserted by SPAG
	
      DIMENSION Cang(Nelem) , Nodmat(Nelem,9) , Sang(Nelem)
      nold = 0
      IF ( Nout==1 ) WRITE (11,1101)
 100  CONTINUE                                        !Nodmat denotes the node number matrix
      if(ModDims23==2) READ (14,*) n , (Nodmat(n,i),i = 1,5) , Sang(n),
     &NodMatMat(nodmat(n,5),5) 
      if(ModDims23==3) READ (14,*) n , (Nodmat(n,i),i = 1,9) , Sang(n),
     &NodMatMat(nodmat(n,9),9) 
      ! 5: col 
      ! n= computational element number. 
      ! Nodmat(:,1:4): denote computational node number, 
      ! Nodmat(:,5): denotes associated material element number, 
      ! sang denotes angle.
      ! NodMatMat(:,1:4): Computational node number associated with material element.
      ! NodMatMat(:,5): Associated material Zone number.
      IF ( Nodmat(n,4)==0 ) Nodmat(n,4) = Nodmat(n,3) !if traiangletriangle elem, node 3 =  node 4, col 3 = col 4 because default col number =5
      IF ( n/=nold + 1 ) THEN   ! /= denote 'not equal' in Fortran
C--     generate element information for elements between two given
C       elements
        ndif = (Nodmat(n,1) - Nodmat(nold,1))/(n - nold) !the difference of node numnber, used for entire node number setting
        DO i = nold + 1 , n - 1
          DO j = 1 , 4
            Nodmat(i,j) = Nodmat(i - 1,j) + ndif ! set the node number to the entire nodes
          ENDDO
          nodmat(i,9) = Nodmat(i - 1,5) ! set material peropty, homogenuous 
          Sang(i) = Sang(i - 1)  ! set angle
        ENDDO
        nold = n
        IF ( n/=Nelem ) GOTO 100
      ELSEIF ( n/=Nelem ) THEN
        nold = n
        GOTO 100
      ENDIF
      
      if(ModDims23==2) then
          ! 2-D
          DO n = 1 , Nelem
            IF ( Nout==1 ) WRITE(11,1102) n,Nodmat(n,1),Nodmat(n,2),
     & Nodmat(n,3),Nodmat(n,4),nodmat(n,5),Sang(n)
            dummy = 0.017453293*Sang(n)   !JSC,change from 0.17453293	   ! pi/180 = 0.017453293
            Sang(n) = SIN(dummy)
            Cang(n) = COS(dummy)
          ENDDO
      else
          ! 3D
          do n=1,nelem
              dummy=3.141592654/180.*Sang(n)
              cc(n,1,1)=COS(dummy)
              cc(n,1,2)=SIN(dummy)
              cc(n,1,3)=SIN(dummy)
              cc(n,2,1)=SIN(dummy)
              cc(n,2,2)=COS(dummy)
              cc(n,2,3)=SIN(dummy)
              cc(n,3,1)=SIN(dummy)
              cc(n,3,2)=SIN(dummy)
              cc(n,3,3)=COS(dummy)
          enddo
      endif
      
      
      RETURN
 1101 FORMAT (////,' ELEMENT INFORMATION',//,
     &        ' ELEMENT    C O R N E R  N O D E S    MATERIAL    ANGLE',
     &        /)
 1102 FORMAT (I6,I9,3I6,I10,E14.3)
 1201 FORMAT (6I10,E10.3)
      END SUBROUTINE ELMDAT

!******************************************************************************
!******************************************************************************
      subroutine obvDat(Nodhead_all,nhead_all,name_all,
     &max_nhead,nctimes)
      implicit none
      
      integer max_nhead
      integer temp,i,j
      
      integer nctimes
      integer nhead_all(nctimes),Nodhead_all(nctimes,max_nhead)
      character*40 name_all(nctimes,max_nhead)
        
      ! Nodhead_all format
      ! stress1  ob1  ob2  ...
      ! stress2  ob1  ob2  ...
      ! ...
      ! 
      ! name_all format
      ! stress1  ob1  ob2  ...
      ! stress2  ob1  ob2  ...
      ! ...
      ! 
      do j=1,nctimes
        READ (21,*) temp,nhead_all(j)   !No. of nodes where hydrographys are to be printed.
        do i=1,nhead_all(j)
          READ (21,*) Nodhead_all(j,i),name_all(j,i)
        enddo
      enddo
      
      close(21)
      
      return
      end subroutine obvDat
!******************************************************************************
!******************************************************************************
	subroutine UpdateObvDat(Nodhead_all,nhead_all,name_all,
     &max_nhead,nctimes,nodhead,nhead,idhead,name,nbtc,idbtc,kct)
      implicit none
      
      integer i,j
      
      integer nctimes
      integer nhead_all(nctimes),Nodhead_all(nctimes,max_nhead)
      character*40 name_all(nctimes,max_nhead)
      
      integer nodhead(max_nhead),nhead,idhead,nbtc,idbtc,max_nhead
      integer kct
      character*40 name(max_nhead)
        
    
      nhead = nhead_all(kct)   !No. of nodes where hydrographys are to be printed.
      nbtc = nhead
      
c---------check if hydrography output is needed
      idhead = 1  !flag for hydrography printing
      IF ( nhead==0 ) THEN
        nhead = 1
        idhead = 0
      ENDIF 
c---------check if concentration breakthrough output is needed
      idbtc = 1   !flag for breakthrough printing
      IF ( nbtc==0 ) THEN
        nbtc = 1
        idbtc = 0
      ENDIF
      
      IF ( Idhead>0 ) then
        do i=1,Nhead
          Nodhead(i) = Nodhead_all(kct,i)
          name(i) = name_all(kct,i)
        enddo
      ENDIF
      
      
      return
      end subroutine UpdateObvDat
!**********************************************************************************
!**********************************************************************************
      subroutine read_time_vary_prescribed_head_bc(pmsic,Kode,
     &      timep,dt,tmax,Nnode,kfltyp,ihead,z,
     &      col_tvhbc,
     &      total_time_tvhbc,total_node_tvhbc,node_number_tvhbc,
     &      time_tvhbc,bc_tvhbc)
      implicit none
	! p, p1, ppp in vasaft2 code are all in pressure head.
	!=================================================================================!
	! Time varying prescribed head boundary condition (added by Yu-Li Wang, 2015.06)  !
	!=================================================================================!
	! Search "Time varying prescribed head boundary condition." for modified locations.
	! 
	! Define new variables:
	!----------------------------------------------------------------------------------------
	!! tvhbc = time vary head boundary condition.
	!		total_node_tvhbc: amount of tvhbc nodes.
	!		total_time_tvhbc: amount of tvhbc time.
	!		node_number_tvhbc: node number of given tvhbc node.
	!		time_tvhbc: starting time point of prescribed tvhbc.
	!		bc_tvhbc: prescribed pressure/total head of given tvhbc node.
	!               Will depend on variable ihead in problem.dat
	!		
	!		col_tvhbc: replace bc by specific column.
	!=================================================================================
	! time_vary_h_bc_tvhbc.dat format
	!---------------------------------------------------------------------------------
	! total_node
	! total_time
	!      time1, time2, ......
	! node number, head1, head2, ......
	! node number, head1, head2, ......
	!	......
	!	......
	!
	! Example:
	!	5
	!	10
	!	   0 1 2 3 ...... 10
	!	10 0.1 0.1 0.5 0.1 ...... 0.1
	!	23 0.1 0.1 0.5 0.5 ...... 0.1
	!	......
	!	......
	!	25 0.1 0.1 0.1 0.5 ...... 0.1
	!=================================================================================
	!
	
	real*8 timep, dt, tmax, pmsic, z
	Integer Nnode, Kode, kfltyp, ihead
	dimension Kode(Nnode), pmsic(Nnode), z(Nnode)
	
	Integer col_tvhbc
	Integer total_time_tvhbc, total_node_tvhbc
	
	Integer node_number_tvhbc(total_node_tvhbc,1)
	real*8 time_tvhbc(1,total_time_tvhbc+2), 
     &                bc_tvhbc(total_node_tvhbc,total_time_tvhbc+2)
	Integer i, j, k

	
	! Read data
      ! Read the time which the BC is going to be changed.
	read(90,*) (time_tvhbc(1,j),j = 1,total_time_tvhbc)
	
      ! Set the last BC's time larger than the maximum simulation time.
	time_tvhbc(1,total_time_tvhbc+1) = tmax + 100000 
      
	! Read the changed BC.
	do i=1, total_node_tvhbc
	    read(90,*) node_number_tvhbc(i,1),
     &                 (bc_tvhbc(i,j),j = 1,total_time_tvhbc)
          ! Set BC at maximum simulation time equals to the last given BC.
	    bc_tvhbc(i,total_time_tvhbc+1) = 
     &                        bc_tvhbc(i,total_time_tvhbc)
          ! Set knode = 1.
          ! Boundary nodes condition. 
          ! Code for the flow simulation at this node. 
          ! 1=Dirichlet condition (prescribed head), 0=prescribed flux.
          Kode(node_number_tvhbc(i,1)) = 1
	enddo
	
	! Change from total head to pressure head.
      if(kfltyp>0) then
		  do i=1,total_node_tvhbc
			  j=node_number_tvhbc(i,1)
			  do k=1,total_time_tvhbc
			      bc_tvhbc(i,k) = bc_tvhbc(i,k) - ihead*z(j)
              enddo
	    enddo		
      endif
	
	! Set initial BC's time <= (timep+dt)
      ! Set initial BC's time < 0
	!if (time_tvhbc(1,1)>(timep+dt)) then
      if (time_tvhbc(1,1)>0) then
	    do i=1, total_time_tvhbc+1
	        time_tvhbc(1,total_time_tvhbc+3-i) = 
     &                      time_tvhbc(1,total_time_tvhbc+2-i)
	        bc_tvhbc(:,total_time_tvhbc+3-i) = 
     &                      bc_tvhbc(:,total_time_tvhbc+2-i)
          enddo
	    
	    ! Set initial BC condition = bc.dat
	    !time_tvhbc(1,1) = timep+dt
          time_tvhbc(1,1) = 0
	    do i = 1, total_node_tvhbc
	        bc_tvhbc(i,1) = pmsic(node_number_tvhbc(i,1))
          enddo
      else
          time_tvhbc(1,total_time_tvhbc+2)=
     &     time_tvhbc(1,total_time_tvhbc+1)
          bc_tvhbc(:,total_time_tvhbc+2) = 
     &                      bc_tvhbc(:,total_time_tvhbc+1)
          
	    ! Update pmsic
	    do i = 1, total_node_tvhbc
	        pmsic(node_number_tvhbc(i,1)) = bc_tvhbc(i,1)
          enddo
	endif
	        
	col_tvhbc = 1
	close(90)
	
	return
	!================================================================================!
	! End of time varying prescribed head boundary condition                         !
	!================================================================================!
      end subroutine read_time_vary_prescribed_head_bc
!**********************************************************************************
!**********************************************************************************
      subroutine time_vary_prescribed_head_bc(P,P1,
     &      timep,dt,Nnode,
     &      col_tvhbc,
     &      total_time_tvhbc,total_node_tvhbc,node_number_tvhbc,
     &      time_tvhbc,bc_tvhbc)
      implicit none
	
	real*8 P, P1, timep, dt
	Integer Nnode
	dimension P(Nnode), P1(Nnode)
	
	Integer col_tvhbc
	Integer total_time_tvhbc, total_node_tvhbc
	
	Integer node_number_tvhbc(total_node_tvhbc,1)
	real*8 time_tvhbc(1,total_time_tvhbc+2), 
     &                bc_tvhbc(total_node_tvhbc,total_time_tvhbc+2)

	Integer i
      
      real*8 t,tmax,tmin,hmax,hmin
   	
   	
	! If current simulation time >= given prescribed head BC time,
	! renew prescribed head boundary condition.
1	if ((timep+dt)>=time_tvhbc(1,col_tvhbc) .and. 
     &                  (timep+dt)<time_tvhbc(1,col_tvhbc+1)) then
		do i = 1, total_node_tvhbc
              ! Step
			!P(node_number_tvhbc(i,1)) = bc_tvhbc(i,col_tvhbc)
			!P1(node_number_tvhbc(i,1)) = bc_tvhbc(i,col_tvhbc)
              
              ! Linear interpolation
              t=timep+dt
              tmax=time_tvhbc(1,col_tvhbc+1)
              tmin=time_tvhbc(1,col_tvhbc)
              hmax=bc_tvhbc(i,col_tvhbc+1)
              hmin=bc_tvhbc(i,col_tvhbc)
			P(node_number_tvhbc(i,1)) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
			P1(node_number_tvhbc(i,1)) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
		enddo
      else
		col_tvhbc = col_tvhbc + 1
		goto 1
	endif
      
      return
	!================================================================================!
	! End of time varying prescribed head boundary condition                         !
	!================================================================================!
      end subroutine time_vary_prescribed_head_bc
!**********************************************************************************
!**********************************************************************************
      subroutine read_time_vary_prescribed_flux_bc(Q,timep,dt,tmax,
     &      Nnode,Kode,col_tvfbc,
     &      total_time_tvfbc,total_node_tvfbc,node_number_tvfbc,
     &      time_tvfbc,bc_tvfbc)
      implicit none
	! Positive Q in vasaft2 code means source or recharge into the domain.
	! Negitive Q in vasaft2 code means sink or discharge out of the domain.
	!=================================================================================!
	! Time varying prescribed flux boundary condition (added by Yu-Li Wang, 2015.06)  !
	!=================================================================================!
	! Search "Time varying prescribed flux boundary condition." for modified locations.
	! 
	! Define new variables:
	!----------------------------------------------------------------------------------------
	!! tvfbc = time vary flux boundary condition.
	!		total_node_tvfbc: amount of tvfbc nodes.
	!		total_time_tvfbc: amount of tvfbc time.
	!		node_number_tvfbc: node number of given tvfbc node.
	!		time_tvfbc: starting time point of prescribed tvfbc.
	!		bc_tvfbc: prescribed flux of given tvfbc node.
	!		
	!		col_tvfbc: replace bc by specific column.
	!=================================================================================
	! time_vary_f_bc_tvfbc.dat format
	!---------------------------------------------------------------------------------
	! total_node
	! total_time
	!      time1, time2, ......
	! node number, flux1, flux2, ......
	! node number, flux1, flux2,  .....
	!	......
	!	......
	!
	! Example:
	!	5
	!	10
	!	   0 1 2 3 ...... 10
	!	10 0.1 0.1 0.5 0.1 ...... 0.1
	!	23 0.1 0.1 0.5 0.5 ...... 0.1
	!	......
	!	......
	!	25 0.1 0.1 0.1 0.5 ...... 0.1
	!=================================================================================
	!
	
	real*8 Q, timep,dt, tmax
	Integer Nnode, Kode
	dimension Q(Nnode), Kode(Nnode)
	
	Integer col_tvfbc
	Integer total_time_tvfbc, total_node_tvfbc
	
	Integer node_number_tvfbc(total_node_tvfbc,1)
	real*8 time_tvfbc(1,total_time_tvfbc+2),
     &       bc_tvfbc(total_node_tvfbc,total_time_tvfbc+2)
	
	Integer i,j


      ! Read the time which the BC is going to be changed.
	read(90,*) (time_tvfbc(1,j),j = 1,total_time_tvfbc)

	        
      ! Set the last BC's time larger than the maximum simulation time.
	time_tvfbc(1,total_time_tvfbc+1) = tmax + 100000 
       		
	! Read the changed BC.
	do i=1, total_node_tvfbc
	    read(90,*) node_number_tvfbc(i,1),
     &                 (bc_tvfbc(i,j),j = 1,total_time_tvfbc)
          ! Set BC at maximum simulation time equals to the last given BC.
	    bc_tvfbc(i,total_time_tvfbc+1) = 
     &                        bc_tvfbc(i,total_time_tvfbc)  
          ! Set knode = 0.
          ! Boundary nodes condition. 
          ! Code for the flow simulation at this node. 
          ! 1=Dirichlet condition (prescribed head), 0=prescribed flux.
          Kode(node_number_tvfbc(i,1)) = 0
      enddo
       		  
      ! Set initial BC's time <= (timep+dt)
      ! Set initial BC's time < 0
	!if (time_tvfbc(1,1)>(timep+dt)) then
      if (time_tvfbc(1,1)>0) then
	    do i=1, total_time_tvfbc+1
	        time_tvfbc(1,total_time_tvfbc+3-i) = 
     &                      time_tvfbc(1,total_time_tvfbc+2-i)
	        bc_tvfbc(:,total_time_tvfbc+3-i) = 
     &                      bc_tvfbc(:,total_time_tvfbc+2-i)
          enddo
	            
	    ! Set initial BC condition = bc.dat
	    !time_tvfbc(1,1) = timep+dt
          time_tvfbc(1,1) = 0
	    do i = 1, total_node_tvfbc
	        bc_tvfbc(i,1) = Q(node_number_tvfbc(i,1))
	    enddo
      else
          time_tvfbc(1,total_time_tvfbc+2)=
     &     time_tvfbc(1,total_time_tvfbc+1)
          bc_tvfbc(:,total_time_tvfbc+2) = 
     &                      bc_tvfbc(:,total_time_tvfbc+1)
	endif
	        
	col_tvfbc = 1
	close(90)
	   
      return
	!================================================================================!
	! End of time varying prescribed flux boundary condition                         !
	!================================================================================!
      end subroutine read_time_vary_prescribed_flux_bc
!**********************************************************************************
!**********************************************************************************
      subroutine time_vary_prescribed_flux_bc(Q,timep,dt,Nnode,
     &      col_tvfbc,
     &      total_time_tvfbc,total_node_tvfbc,node_number_tvfbc,
     &      time_tvfbc,bc_tvfbc)
      implicit none
	
	real*8 Q, timep,dt
	Integer Nnode
	dimension Q(Nnode)
	
	Integer first_time_read_tvfbc
	Integer col_tvfbc
	Integer total_time_tvfbc, total_node_tvfbc
	
	Integer node_number_tvfbc(total_node_tvfbc,1)
	real*8 time_tvfbc(1,total_time_tvfbc+2),
     &       bc_tvfbc(total_node_tvfbc,total_time_tvfbc+2)
	
	Integer i
      
      real*8 t,tmax,tmin,hmax,hmin
	

	! If current simulation time >= given prescribed head BC time,
	! renew prescribed head boundary condition.
1	if ((timep+dt)>=time_tvfbc(1,col_tvfbc) .and. 
     &                  (timep+dt)<time_tvfbc(1,col_tvfbc+1)) then
		do i = 1, total_node_tvfbc
              ! Step
			!Q(node_number_tvfbc(i,1)) = bc_tvfbc(i,col_tvfbc)
              
              ! Linear interpolation
              t=timep+dt
              tmax=time_tvfbc(1,col_tvfbc+1)
              tmin=time_tvfbc(1,col_tvfbc)
              hmax=bc_tvfbc(i,col_tvfbc+1)
              hmin=bc_tvfbc(i,col_tvfbc)
			Q(node_number_tvfbc(i,1)) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
		enddo
	else
		col_tvfbc = col_tvfbc + 1
		goto 1
	endif
	
	return
	!================================================================================!
	! End of time varying prescribed flux boundary condition                         !
	!================================================================================!
      end subroutine time_vary_prescribed_flux_bc
!**********************************************************************************
!**********************************************************************************
      subroutine read_time_vary_seepage_flux_bc(Q,timep,dt,tmax,
     &      Nnode,Kode,col_tvsfbc,
     &      total_time_tvsfbc,total_node_tvsfbc,node_number_tvsfbc,
     &      time_tvsfbc,bc_tvsfbc)
      implicit none
	! Positive Q in vasaft2 code means source or recharge into the domain.
	! Negitive Q in vasaft2 code means sink or discharge out of the domain.
	!=================================================================================!
	! Time varying seepage flux boundary condition (added by Yu-Li Wang, 2015.06)  !
	!=================================================================================!
	! Search "Time varying seepage flux boundary condition." for modified locations.
	! 
	! Define new variables:
	!----------------------------------------------------------------------------------------
	!! tvsfbc = time vary seepage flux boundary condition.
	!		total_node_tvsfbc: amount of tvsfbc nodes.
	!		total_time_tvsfbc: amount of tvsfbc time.
	!		node_number_tvsfbc: node number of given tvsfbc node.
	!		time_tvsfbc: starting time point of prescribed tvsfbc.
	!		bc_tvsfbc: prescribed flux of given tvsfbc node.
	!		
	!		col_tvsfbc: replace bc by specific column.
	!=================================================================================
	! time_vary_seepage_f_bc_tvsfbc.dat format
	!---------------------------------------------------------------------------------
	! total_node
	! total_time
	!      time1, time2, ......
	! node number, flux1, flux2, ......
	! node number, flux1, flux2,  .....
	!	......
	!	......
	!
	! Example:
	!	5
	!	10
	!	   0 1 2 3 ...... 10
	!	10 0.1 0.1 0.5 0.1 ...... 0.1
	!	23 0.1 0.1 0.5 0.5 ...... 0.1
	!	......
	!	......
	!	25 0.1 0.1 0.1 0.5 ...... 0.1
	!=================================================================================
	!
	
	real*8 Q, timep,dt, tmax
	Integer Nnode, Kode
	dimension Q(Nnode), Kode(Nnode)
	
	Integer col_tvsfbc
	Integer total_time_tvsfbc, total_node_tvsfbc
	
	Integer node_number_tvsfbc(total_node_tvsfbc,1)
	real*8 time_tvsfbc(1,total_time_tvsfbc+2),
     &       bc_tvsfbc(total_node_tvsfbc,total_time_tvsfbc+2)
	
	Integer i,j


      ! Read the time which the BC is going to be changed.
	read(90,*) (time_tvsfbc(1,j),j = 1,total_time_tvsfbc)

	        
      ! Set the last BC's time larger than the maximum simulation time.
	time_tvsfbc(1,total_time_tvsfbc+1) = tmax + 100000 
       		
	! Read the changed BC.
	do i=1, total_node_tvsfbc
	    read(90,*) node_number_tvsfbc(i,1),
     &                 (bc_tvsfbc(i,j),j = 1,total_time_tvsfbc)
          ! Set BC at maximum simulation time equals to the last given BC.
	    bc_tvsfbc(i,total_time_tvsfbc+1) = 
     &                        bc_tvsfbc(i,total_time_tvsfbc)  
          ! Set knode = 0.
          ! Boundary nodes condition. 
          ! Code for the flow simulation at this node. 
          ! 1=Dirichlet condition (prescribed head), 0=prescribed flux,
          ! -2=seepage face with initial flux.
          Kode(node_number_tvsfbc(i,1)) = -2
      enddo
       		  
      ! Set initial BC's time <= (timep+dt)
      ! Set initial BC's time < 0
	!if (time_tvsfbc(1,1)>(timep+dt)) then
      if (time_tvsfbc(1,1)>0) then
	    do i=1, total_time_tvsfbc+1
	        time_tvsfbc(1,total_time_tvsfbc+3-i) = 
     &                      time_tvsfbc(1,total_time_tvsfbc+2-i)
	        bc_tvsfbc(:,total_time_tvsfbc+3-i) = 
     &                      bc_tvsfbc(:,total_time_tvsfbc+2-i)
	    enddo
	            
	    ! Set initial BC condition = bc.dat
	    !time_tvsfbc(1,1) = timep+dt
          time_tvsfbc(1,1) = 0
	    do i = 1, total_node_tvsfbc
	        bc_tvsfbc(i,1) = Q(node_number_tvsfbc(i,1))
	    enddo
      else
          time_tvsfbc(1,total_time_tvsfbc+2)=
     &     time_tvsfbc(1,total_time_tvsfbc+1)
          bc_tvsfbc(:,total_time_tvsfbc+2) =
     &                      bc_tvsfbc(:,total_time_tvsfbc+1)
	endif
	        
	col_tvsfbc = 1
	close(90)
	   
      return
	!================================================================================!
	! End of time varying prescribed flux boundary condition                         !
	!================================================================================!
      end subroutine read_time_vary_seepage_flux_bc
!**********************************************************************************
!**********************************************************************************
      subroutine time_vary_seepage_flux_bc(Q,q_seepage_bc,
     &      timep,dt,Nnode,
     &      col_tvsfbc,
     &      total_time_tvsfbc,total_node_tvsfbc,node_number_tvsfbc,
     &      time_tvsfbc,bc_tvsfbc)
      implicit none
	
	real*8 Q, timep,dt,q_seepage_bc
	Integer Nnode
	dimension Q(Nnode),q_seepage_bc(Nnode)
	
	Integer first_time_read_tvsfbc
	Integer col_tvsfbc
	Integer total_time_tvsfbc, total_node_tvsfbc
	
	Integer node_number_tvsfbc(total_node_tvsfbc,1)
	real*8 time_tvsfbc(1,total_time_tvsfbc+2),
     &       bc_tvsfbc(total_node_tvsfbc,total_time_tvsfbc+2)
	
	Integer i
      
      real*8 t,tmax,tmin,hmax,hmin
	

	! If current simulation time >= given prescribed head BC time,
	! renew prescribed head boundary condition.
1	if ((timep+dt)>=time_tvsfbc(1,col_tvsfbc) .and. 
     &                  (timep+dt)<time_tvsfbc(1,col_tvsfbc+1)) then
		do i = 1, total_node_tvsfbc
              ! Step
			!Q(node_number_tvsfbc(i,1)) = bc_tvsfbc(i,col_tvsfbc)
			!q_seepage_bc(node_number_tvsfbc(i,1)) = bc_tvsfbc(i,col_tvsfbc)
              
              ! Linear interpolation
              t=timep+dt
              tmax=time_tvsfbc(1,col_tvsfbc+1)
              tmin=time_tvsfbc(1,col_tvsfbc)
              hmax=bc_tvsfbc(i,col_tvsfbc+1)
              hmin=bc_tvsfbc(i,col_tvsfbc)
			Q(node_number_tvsfbc(i,1)) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
			q_seepage_bc(node_number_tvsfbc(i,1)) = 
     &            (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
		enddo
	else
		col_tvsfbc = col_tvsfbc + 1
		goto 1
	endif
	
	return
	!================================================================================!
	! End of time varying prescribed flux boundary condition                         !
	!================================================================================!
      end subroutine time_vary_seepage_flux_bc
      
      
      subroutine EstBCHead(bchflag,cxBCH,cyBCH,ctBCH,varBCH,modelBCH,
     &BCHtCenter, 
     &nBCHdata,lBCHdata,BCHdata,BCHdata_In_BCHt,
     &ntBCH,BCHt,tmax)
      !================================================================================!
      ! Read parameter of estimating boundary head.                                    !
      ! Estimate boundary head yuli 2017.10.16                                         !
      !================================================================================!
      IMPLICIT NONE
      
      integer m,n,i,ii,maxnd
      parameter(maxnd=20000)
      
      ! Prior.con
      integer bchflag
      real*8 cxBCH,cyBCH,ctBCH,varBCH
      integer modelBCH
      
      ! Hard data
      integer nBCHdata,lBCHdata(maxnd)
      real*8 BCHdata(maxnd,2)
      real*8 BCHdataStart(maxnd),BCHdataEnd(maxnd)
      integer BCHdata_In_BCHt(maxnd)
      real*8 tmp_stime(maxnd),tmp_etime(maxnd)
      
      ! Estimated pumping time increment
      integer ntBCH
      real*8 BCHt(maxnd),BCHtCenter(maxnd),tmax
      
      
      open(777,file='BCHinput.dat')
      
      ! Prior.con
      read(777,*) bchflag
      if(bchflag/=1) then
          close(777)
          return
      endif
      read(777,*) cxBCH,cyBCH,ctBCH,varBCH,modelBCH
      
      ! Hard data (node number)
      ! Head represents:
      ! BCHdataStart <= x < BCHdataEnd
	read(777,*) nBCHdata
      do m=1,nBCHdata
          read(777,*) lBCHdata(m),BCHdata(m,2),BCHdataStart(m),
     & BCHdataEnd(m)
          BCHdata(m,1) = lBCHdata(m)
          if(BCHdataStart(m)<-0.0000001) BCHdataStart(m)=0
          if(BCHdataEnd(m)>tmax) BCHdataEnd(m)=tmax
      enddo
      
      ! Estimated pumping time increment
      read(777,*) ntBCH
      if(ntBCH<=1) then
          ntBCH=1
          BCHt(1)=tmax
          BCHtCenter(1)=tmax/2
          
          ! pdata_In_pumpt
          do m=1,nBCHdata
            BCHdataStart(m)=0
            BCHdataEnd(m)=tmax
            BCHdata_In_BCHt(m)=1
          enddo
      else
        ! Read pumping time increment to be estimated
        ! est. rate represents:
        ! pumpt(n) <= x < pumpt(n+1)
        n=1
        read(777,*) BCHt(n)
        !!!!! pumpt starts from 0
        !if(pumpt(n)<=0.0000001) then
        !  ntpump=ntpump-1
        !  n=n-1
        !endif
        if(BCHt(1)<-0.0000001) then
          BCHt(1)=0
        elseif(BCHt(n)>0.0000001) then
          BCHt(2)=BCHt(n)
          n=n+1
          BCHt(1)=0
          ntBCH=ntBCH+1
        endif
        
        !do m=1,ntpump-1
        !!!!! pumpt starts from 0
        do m=1,ntBCH-2
          n=n+1
          read(777,*) BCHt(n)
          if(BCHt(n)>=tmax) then
              BCHt(n)=tmax
              ntBCH=n
              exit
          endif
        enddo
        if(BCHt(n)<tmax) then
          ntBCH=ntBCH+1
          BCHt(n+1) = tmax
        endif
        
        ! Insert hard data time into pumpt
        do m=1,nBCHdata
          call sorttime(BCHdataStart(m),BCHt,ntBCH,maxnd)
          call sorttime(BCHdataEnd(m),BCHt,ntBCH,maxnd)
        enddo
        
        ! If hard data time belongs to more than one time increment in pumpt,
        ! discretize it.
        do m=1,nBCHdata
          do n=1,ntBCH
            if(BCHdataStart(m)== BCHt(n).and. 
     &         BCHdataEnd(m)==BCHt(n+1)) then
              ii=0
              exit
            elseif(BCHdataStart(m)/= BCHt(n).and. 
     &         BCHdataEnd(m)/=BCHt(n+1)) then
              continue
            else
              ii=0
              do i=n,ntBCH
                ii=ii+1
                tmp_stime(ii)=BCHt(i)
                tmp_etime(ii)=BCHt(i+1)
                if(BCHt(i+1)==BCHdataEnd(m)) exit
              enddo
              exit
            endif
          enddo
          if(ii/=0) then
            BCHdataStart(m) = tmp_stime(1)
            BCHdataEnd(m) = tmp_etime(1)
            do i=2,ii
              nBCHdata = nBCHdata + 1
              lBCHdata(nBCHdata) = lBCHdata(m)
              BCHdata(nBCHdata,1) = lBCHdata(m)
              BCHdata(nBCHdata,2) = BCHdata(m,2)
              BCHdataStart(nBCHdata) = tmp_stime(i)
              BCHdataEnd(nBCHdata) = tmp_etime(i)
            enddo
          endif
        enddo
        
        ! pdata_In_pumpt
        do m=1,nBCHdata
          do n=1,ntBCH
            if(BCHdataStart(m)== BCHt(n).and. 
     &         BCHdataEnd(m)==BCHt(n+1)) then
              BCHdata_In_BCHt(m)=n
              exit
            endif
          enddo
        enddo
        
        !!!!! pumpt starts from 0
        do m=1,ntBCH-1
          BCHt(m)=BCHt(m+1)
        enddo
        ntBCH=ntBCH-1
        !!!!! pumpt starts from 0
        !!!!! above, pumpt starts from 0
        !!!!! below, pumpt starts from >0
        
        
        ! Generate center coordinate of pumping rate increment
        BCHtCenter(1)=(BCHt(1)-0)/2+0
        do m=2,ntBCH-1
          BCHtCenter(m)=
     &           (BCHt(m)-BCHt(m-1))/2+BCHt(m-1)
        enddo
        BCHtCenter(ntBCH)=(tmax-BCHt(m-1))/2+BCHt(m-1)
      endif
      
      close(777)
      
      return
      !================================================================================!
      ! Read parameter of estimating boundary head.                                    !
      ! Estimate boundary head yuli 2017.10.16                                         !
      !================================================================================!
      endsubroutine EstBCHead
***************************************************************************
***************************************************************************
      subroutine EstBCH_adjust(nnode,time,P,P1,kode,
     & ntBCH,BCH_node,BCHt)
      !================================================================================!
      ! ! Estimate boundary head yuli 2017.10.16                                       !
      !================================================================================!
      IMPLICIT NONE
      
      INTEGER Nnode,kode(nnode)
      REAL*8 P(Nnode),P1(Nnode),time
      
      integer i,j,n
      
      integer ntBCH
      real*8 BCH_node(nnode*ntBCH),BCHt(ntBCH)
      
      integer pick_i,pick_ii
      real*8 tmp1_BCH_node(nnode),tmp2_BCH_node(nnode)
      
      real*8 t,tmax,tmin,hmax,hmin
      
      
      if(ntBCH==1) then
	    ! renew prescribed head boundary condition.
          do n=1,nnode
              if(kode(n)>=1) then
                  P(n) = BCH_node(n)
                  P1(n) = BCH_node(n)
              endif
          enddo
      
      else
          ! Select head in the current time
          do i=1,ntBCH
            if(time-BCHt(i)<1e-7) then
              do n=1,nnode
                tmp1_BCH_node(n)=BCH_node((i-1)*nnode+n)
                j=i*nnode+n
                if(j>nnode*ntBCH) then
                    j=(i-1)*nnode+n
                endif
                tmp2_BCH_node(n)=BCH_node(j)
              enddo
              pick_i=i
              exit
            endif
          enddo 
          
          pick_ii=pick_i+1
          if(pick_ii>ntBCH) pick_ii=ntBCH

	    ! renew prescribed head boundary condition.
          do n=1,nnode
              if(kode(n)>=1) then
                  ! Step
                  !P(n) = tmp1_BCH_node(n)
                  !P1(n) = tmp1_BCH_node(n)
              
                  ! Linear interpolation
                  t=time
                  tmax=BCHt(pick_ii)
                  tmin=BCHt(pick_i)
                  hmax=tmp2_BCH_node(n)
                  hmin=tmp1_BCH_node(n)
                  P(n) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
                  P1(n) = (t-tmin)/(tmax-tmin)*(hmax-hmin)+hmin
              endif
          enddo
      endif
      
      return
      !================================================================================!
      ! ! Estimate boundary head yuli 2017.10.16                                       !
      !================================================================================!
      endsubroutine EstBCH_adjust
      
      