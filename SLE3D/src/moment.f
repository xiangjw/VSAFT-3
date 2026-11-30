************************************************************************
************************************************************************
!-----Author: Junfeng Zhu Time: March 2004
!-----this subroutine samples the breakthrough curves of pressure heads 
!-----during a pumping event. 
	subroutine SampleBPC(nnode,nelem,nodmat,pms,hdata,nhwdata,lhdata,
     + porw,hdatait,ndb,nts,pmsic,la,DT,maxnhwdata)
      use sle_dims
	implicit none
	integer maxct,nts,nnode,nelem,nhwdata,ndb,maxnhwdata
      parameter(maxct=100)
      character a
      character*2 porw(maxnhwdata)
	integer Nodmat(Nelem,9),lhdata(maxnhwdata)
	real*8 pms(nnode,nts),hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8  pmsic(nnode),pelemic(nhwdata),DT
	integer nus,i,j,k,n,la
	real*8 avgp, BPC(nhwdata) 
      open(unit=45, file='BPCData.out',ACCESS='APPEND')
      nus=4
	if (ndb==1) rewind (45)
	write(45,'("         ", 100I10)') (int(hdata(j-1+ndb,1)),
     cj=1,nhwdata)
	do j=1,nhwdata
		n=int(hdata(j-1+ndb,1))
		!avgp=0.0
		!do k=1,nus
			avgp=pmsic(n)
		!enddo
		!pelemic(j)=avgp/real(nus)
	enddo
	do i=1,la
		do j=1,nhwdata
			n=hdata(j-1+ndb,1)
             ! avgp=0.
             ! do k=1,nus
				avgp=pms(n,i)
            !  enddo
!              bpc(j)=pelemic(j)-avgp/real(nus)
			 bpc(j)=avgp !/real(nus)
		enddo
		write(45,'(f10.4,100f10.3)') i*DT,(bpc(j),j=1,nhwdata)			
      enddo   
      close(45)
      return
      end


************************************************************************
************************************************************************
!     sample the zeroth and first moments of drawdown during a pumping
	subroutine SampleMoment(nnode,nelem,nodmat,pms,hdata,nhwdata,
     + lhdata,porw,hdatait,ndb,nts,pmsic,la,dt,rank,maxnhwdata)
      use sle_dims
	implicit none
	integer maxct,nts,nnode,nelem,nhwdata,ndb,maxnhwdata
      parameter(maxct=100)
      character a
      character*2 porw(maxnhwdata)
	integer Nodmat(Nelem,9),lhdata(maxnhwdata)
	real pms(nnode,nts),hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real pmsic(nnode),pelemic(nhwdata)
	integer nus,i,j,k,n,la,rank
	real avgp, Moment(nhwdata),bpc(nhwdata),dt
	real avgic, avgMoment
      
	if( rank==0) then
		open(unit=46, file='ZeroMomentData.out',ACCESS='APPEND')
		open(unit=57, file='ZeroMomentAll.dat',ACCESS='APPEND')
	endif
	if (rank==1) then
		open(unit=46, file='FirstMomentData.out',ACCESS='APPEND')
		open(unit=57, file='FirstMomentAll.dat',ACCESS='APPEND')

	endif
      nus=4
	if (ndb==1) rewind (46)
	if (ndb==1) rewind (57)
	write(46,'("1   ", I10)') nhwdata

!	calculate the average head at the center of elements
	do j=1,nhwdata
		n=int(hdata(j-1+ndb,1))
		!avgp=0.0
		!do k=1,nus
			avgp=pmsic(n)
		!enddo
		pelemic(j)=avgp !/real(nus)
		moment(j)=0.0
	enddo

!	calculate moments (zeroth and first)	
	do i=1,la
		do j=1,nhwdata
			n=hdata(j-1+ndb,1)
              !avgp=0.
              do k=1,nus
				avgp=pms(n,i)
              enddo
              bpc(j)=pelemic(j)-avgp !/real(nus)
			if (rank==0) then ! zeroth moment
				moment(j)=moment(j)+bpc(j)*dt
			endif
			if (rank==1) then !first moment
				moment(j)=moment(j)+bpc(j)*dt*(dt*i-dt/2)
			endif
		enddo
	enddo
	do i=1,nhwdata
		write(46,'(I10,I10,f12.3)') lhdata(i-1+ndb),
     +		int(hdata(i-1+ndb,1)), moment(i)
	enddo
      close(46)

!	calculate moment for all elements
	do j=1,nelem
		AvgMoment=0.0
		do i=1,la
			avgp=0.0
			avgic=0.0
			do k=1,nus
				avgp=avgp+pms(nodmat(j,k),i)
				avgic=avgic+pmsic(nodmat(j,k))
			enddo
			avgp=avgic/8.0-avgp/8.0
			if (rank==0) AvgMoment=AvgMoment+avgp*dt
			if (rank==1) AvgMoment=AvgMoment+avgp*dt*(dt*i)
		enddo
		write(57,'(I8,f12.3)') j,AvgMoment
	enddo	
	close(57)
				

	return
	end


************************************************************************
************************************************************************
!	April 2004 by Junfeng Zhu
!	Function:transform the input so that the program will calculate the zeroth Moment directly
!	notice: neglect the regional flow prior to pumping
!     the original transient flow is converted steady state flow
!     the pumping rate of steady state flow equals to the pumping time multiplying pumping rate
!     of the transient flow
!	the fluxes of the second boundary equals to fluxes time total simulation time
	Subroutine ZeroMoment(KPROB,nsrc,csrc,nelsrc,qsrc,
     + nnode,Q,DT,TIMKOD,XIF,nPumping,TMAX)
	implicit none
	integer KPROB,nsrc,nnode
	integer nelsrc(nsrc),i
	real qsrc(nsrc),csrc(nsrc)
	real Q(nnode)
	real pumptime,simutime
	real DT, TIMKOD,XIF,TMAX
	integer npumping

	!change problem type from transient to steady state
	KPROB=1
	pumptime=nPumping*DT
	SimuTime=TMAX

	!Change pumpin rate
	do i=1,nsrc
		qsrc(i)=qsrc(i)*pumpTime*-1
	enddo

	!change flux of secondary boundaries
	do i=1,nnode
		Q(i)=q(i)*SimuTime
	enddo

	!update other parameters
	DT=1
	TIMKOD=0
	XIF=0.5


	return
	end


************************************************************************
************************************************************************
!	April 2004 by Junfeng Zhu
!	Fuction: transform the input so that the program will  calculate the first moment directly
!	notice: neglect the regional flow prior to pumping
!	the original transient flow is converted to steady state flow
!	thte pumping rate of converted steady state flow equals Q*t^2/2 (Q is the transient pumping rate)
!	The calculation of the first moment need zeroth moment and specific storage.
	Subroutine FirstMoment(KPROB,nsrc,csrc,nelsrc,qsrc,
     + nnode,Q,DT,TIMKOD,XIF,npumping,TMAX,Moment0,nelem)
	implicit none
	integer KPROB,nsrc,nnode,nelem
	integer nelsrc(nsrc),i
	real qsrc(nsrc),csrc(nsrc)
	real Q(nnode)
	real pumptime,simutime
	real DT, TIMKOD,XIF,TMAX
	real Moment0(nnode)
	character*32 Moment0File
	integer npumping 

	!change problem type from transient to steady state
	KPROB=1
	pumptime=nPumping*DT
	SimuTime=TMAX

	!Change pumpin rate
	do i=1,nsrc
		qsrc(i)=-0.5*qsrc(i)*pumpTime*pumpTime
	enddo

	!change flux of secondary boundaries
	do i=1,nnode
		Q(i)=0.5*q(i)*SimuTime*SimuTime
	enddo

	!read the zeroth moment data
	write(*,*)
	write(*,'("Input the zeroth moment file:  ",\)')
	read(*,'(a)') Moment0File
	open(67,file=Moment0File,status="old")
	do i=1,nnode
		read(67,*) Moment0(i)
	enddo
	close(67)

	!update other parameters
	DT=1
	TIMKOD=0
	XIF=0.5
	return
	end


************************************************************************
************************************************************************
!	calculate sensitivity of the first moment(M1) with respect to Storage (S)
	subroutine SensiJM1S(i,nelem,nnode,pms,adj_f,maxnhwdata,
     + x,y,z,nodmat,nts,nus,JM1S,Moment0)
      use Material
	implicit none
	integer i,nelem,nnode,nts,nus,maxnhwdata
	integer Nodmat(Nelem,9)
	real*8 pms(nnode,nts),adj_f(nnode,0:nts)
	real*8 pg(8),adj(8),JM1S(nelem,maxnhwdata)
	real*8 x(nnode),y(nnode),z(nnode),Moment0(nnode)
	integer n,j
	real*8 w1,w2,w3,sun

	do n=1,nelem
		JM1S(n,i)=0.0
		do j=1,nus
			pg(j)=Moment0(nodmat(n,j))
			adj(j)=adj_f(nodmat(n,j),1)
		enddo
          w1=x(nodmat(n,2))-x(nodmat(n,1))
          w2=y(nodmat(n,9))-y(nodmat(n,1))
          w3=z(nodmat(n,4))-z(nodmat(n,1))
		JM1S(n,i)=ss(n)*sun(pg,adj,w1,w2)
	enddo
	return
	end

********************************************************************************
********************************************************************************
!-----A subroutine to update pumping and time information
	subroutine UpdateMomentTomography(Nsourc,ccsrc,ncelsrc,qsrc,
     *         DT, DTMAX ,DTMUL, TMAX,TIMKOD,MAXRED,kprob,
     *         Momflag,npumping,XIF,
     *         TomoDT,tomoTMAX,TomoNcelsrc,TomoQcsrc,kct,nctimes)
      use sle_dims

	implicit none
	integer i,nsourc,nctimes
	real ccsrc(nsourc),qsrc(nsourc)
	integer ncelsrc(nsourc)
	integer kprob,MomFlag
	real pumptime,SimuTime
	integer npumping
	real DT,DTMAX,DTMUL,TMAX,TIMKOD,MAXRED
	real XIF

	integer maxct,kct
	parameter(maxct=100)
	real TomoDT(nctimes),TomoTMAX(nctimes)
	integer TomoNcelsrc(nctimes,maxct)
	real TomoQcsrc(nctimes,maxct)



!-----Update pumping information
!	do i=1,nsourc
!		ccsrc(i)=0.0
!		read(77,*) ncelsrc(i),qsrc(i)
!	enddo

	
!-----Update time information
!	if (Momflag==1 .or. momflag==0) then
!		read(77,*) DT, DTMAX ,DTMUL, TMAX,TIMKOD,MAXRED
!		pumptime=nPumping*DT
!		SimuTime=TMAX
!	endif

!-----Update pumping information
	do i=1,nsourc
		ccsrc(i)=0.0
		ncelsrc(i)=TomoNcelsrc(kct,i)
		qsrc(i)=TomoQcsrc(kct,i)
	enddo


!-----Update time information
	if (momFlag==1 .or. momflag==0) then
		DT=TomoDT(kct)
		DTMAX=DT
!		DTMUL=TomoDTMUL(kct)
		TMAX=TomoTMAX(kct)
		TIMKOD=DT
!		MAXRED=TomoMAXRED(kct)
		pumptime=nPumping*DT
		SimuTime=TMAX
	endif



!-----update source information for moment
	
	do i=1,Nsourc
		if (momflag==0) qsrc(i)=qsrc(i)*pumpTime*-1
		if (momflag==1)	qsrc(i)=-0.5*qsrc(i)*pumpTime*pumpTime
	enddo

	!update other parameters
	DT=1
	TIMKOD=0
	XIF=0.5


	return
	end
**********************************************************************
**********************************************************************
!	Add next pumping test
	Subroutine AddNextPumping(kct,ndb,nhwdata,nhwdaet,nde,
     * DT,DTMAX,DTMUL,TMAX,
     * TIMKOD,KPROB, TomoDT,TomoTMax,TomoNcelsrc,TomoQcsrc,
     * tomostarttime,tomoendtime,nctimes,
     * nnode,ihead,
     * XIF,ccsrc,ncelsrc,qcsrc,stime,etime,niter,nts,
     & tracstime,tracetime,tomotracstarttime,tomotracendtime,max_nsourc)
      use sle_dims

	implicit none
	integer kct,ndb,nhwdata,nctimes,nde
	integer MomFlag,nnode,
     &        ihead,max_nsourc
	integer nhwdaet(nctimes),n5,n
	real*8 ccsrc(max_nsourc),qcsrc(max_nsourc)
      real*8 stime(max_nsourc),etime(max_nsourc)
      real*8 tracstime(max_nsourc),tracetime(max_nsourc)			!! Format change yu-li
	integer ncelsrc(max_nsourc)
	integer kprob,maxct
	parameter(maxct=10)
	real*8 TomoDT(nctimes),TomoTMAX(nctimes)
	integer TomoNcelsrc(nctimes,maxct)
	real*8 TomoQcsrc(nctimes,maxct)
	real*8 TomoCcsrc(nctimes,maxct)
      real*8 Tomostarttime(nctimes,maxct)
      real*8 tomoendtime(nctimes,maxct)
      real*8 tomotracstarttime(nctimes,maxct)
      real*8 tomotracendtime(nctimes,maxct)
	real*8 DT,DTMAX,DTMUL,TMAX,TIMKOD,MAXRED,XIF
	
	integer N22,i6,N12,N8,N10,N32,niter,nts
	integer TempKct

!	for start from the begining
	!if (kct == 1)  then
	!	ndb=1
	!	nhwdata=nhwdaet(kct)
	!	nde=nhwdaet(kct)
	!else
	!	ndb=ndb+nhwdata
	!	nhwdata=nhwdaet(kct)
	!	nde=nde+nhwdata
	!endif


   !   if (Momflag .ne. 0 .and. Momflag .ne. 1) then !moment
       call UpdateTomography(kct,nctimes,max_nsourc,
     & ncelsrc,qcsrc,ccsrc,stime,etime,tracstime,tracetime,
     * TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & DT,DTMAX,DTMUL,TMAX,TIMKOD,
     * TomoDT,tomoTMAX)
!	else
!	     call UpdateMomentTomography(Nsourc,SGL(n5),SGL(n13),
 !    *	        SGL(n22),DT, DTMAX ,DTMUL, TMAX,TIMKOD,MAXRED,
 !    *            TomoDT,tomoTMAX,TomoNcelsrc,TomoQcsrc,kct,nctimes)
!	 endif !moment
	return
	end