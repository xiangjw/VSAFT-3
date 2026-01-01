      subroutine sample_h(nnode,nhwdata,ndb,maxnhwdata,kprob,dt,
     * hdata,timehdata,p,Q1,Q2,Q3,tn,Conc,stime,porw,hdatait,ModDims23)
      use material
	IMPLICIT NONE 
      ! Sample average nodal pressure at hdata(i,1) locations
      
	integer maxnhwdata,node,nhwdata,nus,ndb,
     *	nnode,kprob
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & timehdata(maxnhwdata)
      character*2 porw(maxnhwdata)
	real*8 stime,dt
      real*8 p(nnode),Q1(nnode),Q2(nnode),Q3(nnode),
     & tn(nnode),Conc(nnode)
      
      integer i,j,n
      real*8 pi
      
      integer ModDims23
      

      !nus=4
      do i=1,nhwdata
          
          ! Check whether hdata time = current time.
          if(KPROB.ne.1) then 
              if(dabs(stime-timehdata(i-1+ndb))>0.0001*dt) then
                  goto 999
              endif
          endif
          
          n=hdata(i-1+ndb,1)
          if(porw(i-1+ndb).eq.'p')then
              ! avgp=0.
              ! do j=1,nus
              !    avgp=p(n)
              ! enddo
              ! avgp=avgp/real(nus)
              !hdatait(i-1+ndb)=avgp
              hdatait(i-1+ndb)=p(n)
              
              ! Difference
              if(ERTflag==1) then
                  n=dipole(i-1+ndb,1)
                  j=dipole(i-1+ndb,2)
                  hdatait(i-1+ndb)=p(n)-p(j)
              endif
          elseif(porw(i-1+ndb).eq.'q1')then
              hdatait(i-1+ndb)=Q1(n)
              !hdatait(i-1+ndb)=log(abs(Q1(n))) ! log flux
          elseif(porw(i-1+ndb).eq.'q2')then
              hdatait(i-1+ndb)=Q2(n)
              !hdatait(i-1+ndb)=log(abs(Q2(n))) ! log flux
          elseif(porw(i-1+ndb).eq.'q3')then
              hdatait(i-1+ndb)=Q3(n)
          elseif(porw(i-1+ndb).eq.'q')then
              ! Flux
              if(ModDims23==2) 
     & hdatait(i-1+ndb)=(Q1(n)**2+Q2(n)**2)**0.5
              if(ModDims23==3) 
     & hdatait(i-1+ndb)=(Q1(n)**2+Q2(n)**2+Q3(n)**2)**0.5
              ! Flux Direction
              !pi=3.14159265358979
              !hdatait(i-1+ndb)=atan(Q2(n)/Q1(n))
              !if(Q1(n)>=0 .and. Q2(n)>=0) then
              !    continue
              !elseif(Q1(n)<0) then
              !    hdatait(i-1+ndb)=pi+hdatait(i-1+ndb)
              !elseif(Q1(n)>=0 .and. Q2(n)<0) then
              !    hdatait(i-1+ndb)=2*pi+hdatait(i-1+ndb)
              !endif
          elseif(porw(i-1+ndb).eq.'w')then
              !hdatait(i-1+ndb)=te(n) ! te: element.
              hdatait(i-1+ndb)=tn(n) ! tn: node.
          elseif(porw(i-1+ndb).eq.'c')then
              hdatait(i-1+ndb)=Conc(n)
          else
              write(*,*)'Pressure or Water sample ?'
              return
          endif
          
999       continue
      enddo
      
      
      return
      endsubroutine sample_h
      
	subroutine sample(otime,fortime,nfor,dt,nback,inversetime,nnode,
     * nts,nts_inv,nt,pms,ppp,adj,adji)
	IMPLICIT NONE	
      
	integer nus,nback,nfor,nts,nts_inv,nnode,nt
      integer i,j,k,m
	
	real*8 dt,stime,time,dtime1,dtime2,temp,otime
	real*8 fortime(nfor),inversetime(nback)
	real*8 pms(nnode,nts_inv),ppp(nnode,nts)
      real*8 adj(nnode,nts_inv),adji(nnode,nts_inv)
      
      
      ! Interpolate adji with same time interval from adj_f.
      ! We need to get correct Jfh by summing up adji with the same time interval.
	stime=inversetime(1)-otime ! timehdata, head sampling time
	nt=stime/dt
	if(stime>nt*dt) nt=nt+1
	
	!sample head	
		m=1
		do j=1,nt
			time=dt*j
			if(j==nt) time=stime
				do k=m,nfor
					if(time<=fortime(k)) then
						m=k
						exit
					endif
				enddo
				
				if ( m==1) then
					dtime2=0.
				else
					dtime1=fortime(m)-fortime(m-1)
					dtime2=time-fortime(m-1)
				endif
			
			if(dtime2>0) then
			  do i=1,nnode
			    ppp(i,j)=(pms(i,m)-pms(i,m-1))/dtime1*dtime2+pms(i,m-1)
			  enddo				
			else
			  do i=1,nnode
			    ppp(i,j)=pms(i,m)
			  enddo				
			endif		
		enddo
	!sample adjoint
		m=nback
		do j=1,nt
			time=dt*j+otime
			if(j==nt) time=inversetime(1)
              do k=m,1,-1
                  if(time<=inversetime(k)) then
                  	m=k
                  	exit
                  endif
              enddo
				
              if (m==nback) then
              	dtime2=0.
              else
              	dtime1=inversetime(m)-inversetime(m+1)
              	dtime2=time-inversetime(m+1)
              endif
				
			!if(dtime2>0) then              ! Yuli corrected 2016.06.10
              if(dtime2>-10**-5 .and.         ! Yuli corrected 2016.06.10
     &dabs(dtime1-dtime2)>(10**-13)*dt) then  ! Yuli corrected 2016.06.10
				do i=1,nnode
	adji(i,j)=(adj(i,m)-adj(i,m+1))/dtime1*dtime2+adj(i,m+1)
				enddo
			else
				do i=1,nnode
				adji(i,j)=adj(i,m)
				enddo
              endif
		enddo
	
      return
	endsubroutine sample

	subroutine sample_FullySat(otime,fortime,nfor,dt,nback,
     * inversetime,nnode,nts,nts_inv,nt,pms,ppp,adj,adji,
     * dt_adj,dtmul,dtmax)
	IMPLICIT NONE	
      
	integer nback,nfor,nts,nts_inv,nnode,nt
	real*8 dt,dtmul,dtmax,otime,stime
	real*8 fortime(nfor),inversetime(nback),
     & pms(nnode,nts_inv),ppp(nnode,nts),
     & adj(nnode,nts_inv),adji(nnode,nts_inv),
     & dt_adj(nts_inv)
      
      integer i,j,k,m,nn
      real*8 sample_time(nts_inv)
	real*8 t1,t2,ts,h1,h2
      
      
      ! For fully sat. only
      ! Create integration intervals
      stime=inversetime(1)-otime ! timehdata, head sampling time
      
      ! Creat the first half of sampling times from dense to loose
      nt=1
      sample_time(nt)=dt
      dt_adj(nt)=dt
      do while(sample_time(nt)<0.5*stime)
          nt=nt+1
          
          dt_adj(nt)=dt_adj(nt-1)*dtmul
          if(dt_adj(nt)>dtmax) dt_adj(nt)=dtmax
          
          sample_time(nt)=sample_time(nt-1)+dt_adj(nt)
      enddo
      
      if(nt>1 .and. sample_time(nt)==0.5*stime) then
          ! If the last picked point is the middle point
          ! Creat the second half of sampling times from loose to dense
          do i=nt+1,2*nt
              dt_adj(i)=dt_adj(2*nt-i+1)
              sample_time(i)=sample_time(i-1)+dt_adj(i)
          enddo
          
          nt=2*nt ! Number of time steps
      elseif(sample_time(1)==0.5*stime) then
          ! If the first point is the middle point
          nt=nt+1
          dt_adj(nt)=dt_adj(nt-1)
          sample_time(nt)=sample_time(nt-1)+dt_adj(nt)
      elseif(nt>1) then
          ! Creat the middle point of sampling time
          dt_adj(nt)=0.5*stime-sample_time(nt-1)
          sample_time(nt)=0.5*stime
      
          ! Creat the second half of sampling times from loose to dense
          do i=nt+1,2*nt
              dt_adj(i)=dt_adj(2*nt-i+1)
              sample_time(i)=sample_time(i-1)+dt_adj(i)
          enddo
          
          nt=2*nt ! Number of time steps
      endif
      
      ! Sampling by linear interpolation
      ! sample head
      call sample_head(nt,nfor,sample_time,fortime,nnode,
     & pms,ppp,nts_inv,nts)
      
      ! sample adjoint
      call sample_adj(nt,nback,sample_time,inversetime,nnode,
     & adj,adji,nts_inv)
      
      
      return
	endsubroutine sample_FullySat
!************************************************************
!************************************************************ 
	subroutine sample_UnSat(otime,fortime,nfor,dt,nback,
     * inversetime,nnode,nts,nts_inv,nt,pms,ppp,adj,adji,
     * dt_adj,dtmul,dtmax)
	IMPLICIT NONE	
      
	integer nback,nfor,nts,nts_inv,nnode,nt
	real*8 dt,dtmul,dtmax,otime,stime
	real*8 fortime(nfor),inversetime(nback),
     & pms(nnode,nts_inv),ppp(nnode,nts),
     & adj(nnode,nts_inv),adji(nnode,nts_inv),
     & dt_adj(nts_inv)
      
      integer i,j,k,m,nn
      real*8 sample_time(nts_inv)
	real*8 t1,t2,ts,h1,h2
      
      
      ! For unsat.
      ! Create integration intervals
      ! Total simulation time
      stime=inversetime(1)-otime ! timehdata, head sampling time
      
      ! Creat the sampling times
      do i=1,nfor
          if(fortime(i)<=stime) then
              sample_time(i)=fortime(i)
              nt=i ! Number of time steps
          else
              exit
          endif
      enddo
      
      ! Insert adj time
      do i=1,nback
          call sorttime(stime-inversetime(i),sample_time,nt,nts_inv)
      enddo
      
      ! Creat dt_adj
      dt_adj(1)=sample_time(1)
      do i=2,nt
          dt_adj(i)=sample_time(i)-sample_time(i-1)
      enddo
      
      ! Sampling by linear interpolation
      ! sample head
      call sample_head(nt,nfor,sample_time,fortime,nnode,
     & pms,ppp,nts_inv,nts)
      
      ! sample adjoint
      call sample_adj(nt,nback,sample_time,inversetime,nnode,
     & adj,adji,nts_inv)
      
      
      return
      endsubroutine sample_UnSat
!************************************************************
!************************************************************ 
      ! Sampling by linear interpolation
      subroutine sample_head(nt,nfor,sample_time,fortime,nnode,
     & pms,ppp,nts_inv,nts)
	implicit none
      
	integer nfor,nts_inv,nts,nnode,nt
	real*8 fortime(nfor),
     & pms(nnode,nts_inv),ppp(nnode,nts)
      
      integer i,j,nn
      real*8 sample_time(nts_inv)
	real*8 t1,t2,ts,h1,h2
      
      
      !sample head
      nn=1
      do i=1,nt
          ! Check sample_time(i) is between which two fortime(j)
          do j=nn,nfor
              if(sample_time(i)<fortime(j)) then
                  nn=j
                  exit
              endif
          enddo
          if(nn==1) nn=2 !!! Need to add h at t=0 to pms and delete this line ! yuli
          
          ! Linear interpolation
          t1=fortime(nn-1)
          t2=fortime(nn)
          ts=sample_time(i)
          do j=1,nnode
              h1=pms(j,nn-1)
              h2=pms(j,nn)
              ppp(j,i)=(h2-h1)/(t2-t1)*(ts-t1)+h1
          enddo
      enddo
      
      
      return
      endsubroutine sample_head
!************************************************************
!************************************************************ 
      ! Sampling by linear interpolation
      subroutine sample_adj(nt,nback,sample_time,inversetime,nnode,
     & adj,adji,nts_inv)
	implicit none
      
      integer nback,nts_inv,nnode,nt
	real*8 inversetime(nback),
     & adj(nnode,nts_inv),adji(nnode,nts_inv)
      
      integer i,j,nn
      real*8 sample_time(nts_inv)
	real*8 t1,t2,ts,h1,h2
      
      
      !sample adjoint
      nn=nback
      do i=1,nt
          ! Check sample_time(i) is between which two inversetime(j)
          t1=sample_time(nt)-sample_time(i)
          do j=nn,1,-1
              t2=inversetime(1)-inversetime(j)
              if(t1>=t2) then
                  nn=j+1
                  exit
              endif
          enddo
          if(nn>nback) nn=nback !!! weird bug, not sure why t1 will = t2 when j=nback ! yuli
          !if(nn==1) nn=2 !!! Avoid the above bug ! yuli
          
          ! Linear interpolation
          t1=inversetime(1)-inversetime(nn-1)
          t2=inversetime(1)-inversetime(nn)
          ts=sample_time(nt)-sample_time(i)
          do j=1,nnode
              h1=adj(j,nn-1)
              h2=adj(j,nn)
              adji(j,i)=(h2-h1)/(t2-t1)*(ts-t1)+h1
          enddo
      enddo
      
      
      return
      endsubroutine sample_adj
!************************************************************
!************************************************************ 