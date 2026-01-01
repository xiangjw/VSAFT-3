***************************************************************************
***************************************************************************
      
      
      
      

      SUBROUTINE writeres_node_pump(niter,nnode,nelem,NodMat,x,y,est,
     &FileID,
     &restart_niter)
      IMPLICIT NONE
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      INTEGER niter,nnode,nelem,Nodmat(Nelem,9)
      integer FileID
      REAL*8 x(nnode),y(nnode),est(nnode)
      !real*8 Rppr_node((nnode*nnode+nnode)/2)
      
      integer k,n
      
      ! Restart
      integer restart_niter
      
      
      if(niter<=1) then
          write(FileID,'(A)') 'title="  "'
          !write(FileID,'(A)') 'Variables="x","y","p","Rppr"'
          write(FileID,'(A)') 'Variables="x","y","p"'
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,',
     &'varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      if(niter<=1) then
        do n=1,nnode
   !       write(FileID,'(4(2XF13.6))') 
   !  &          x(n),y(n),est(n),Rppr_node(n*(n+1)/2)
          write(FileID,'(3(2XF13.6))') 
     &          x(n),y(n),est(n)
        enddo
      else
        do n=1,nnode
          write(FileID,'(2XF13.6)') ,est(n)
        enddo
      endif
      
      if(niter<=1) then
          DO n=1,nelem
            WRITE (FileID,'(4(2XI5))') (NodMat(n,k),k = 1,4)
          ENDDO
      endif
      
      
      RETURN
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      ENDSUBROUTINE writeres_node_pump


      subroutine Find_node_to_be_est_pump_2(node_to_be_est_pump_return,
     & x,y,nodmat,kode,nnode,nmat,x_shift,y_shift)
      implicit none
      
      integer nnode,nmat,node_to_be_est_pump_return
      integer node_to_be_est_pump(2),nodmat(nmat,4),kode(nnode)
      real*8 x(nnode),y(nnode),x_shift,y_shift
      
      integer j,nn,old_node_to_be_est_pump
      real*8 k1,k2
      
      
      node_to_be_est_pump(1)=node_to_be_est_pump_return
      old_node_to_be_est_pump=node_to_be_est_pump(1)
      k1=x(node_to_be_est_pump(1))
      if(x_shift>0) then
        ! Right
        nn=1
3       node_to_be_est_pump(2) = 
     &    node_to_be_est_pump(1) + nn
        k2 = x(node_to_be_est_pump(2))
        
        ! 
        if(k2<=k1) then
            node_to_be_est_pump(2) = 
     &        node_to_be_est_pump(1) + nn -1
            x_shift = k2
            goto 998
        endif
        
        ! Node sould larger than k1+x_shift.
        if(k2<k1+x_shift) then
            nn=nn+1
            goto 3
        endif
        
    !    ! Node sould smaller than searching domain.
    !    node_to_be_est_pump(2) = 
    ! &    node_to_be_est_pump(1) + nn - 1
    !    k2 = x(node_to_be_est_pump(2))
      elseif(x_shift<0) then
        ! Left
        nn=1
5       node_to_be_est_pump(2) = 
     &    node_to_be_est_pump(1) - nn
        k2 = x(node_to_be_est_pump(2))
        
        ! 
        if(k2>=k1) then
            node_to_be_est_pump(2) = 
     &        node_to_be_est_pump(1) + nn -1
            x_shift = k2
            goto 998
        endif
        
        ! Node sould larger than k1+x_shift.
        if(k2>k1+x_shift) then
            nn=nn+1
            goto 5
        endif
        
   !     ! Node sould smaller than searching domain.
   !     node_to_be_est_pump(2) = 
   !  &    node_to_be_est_pump(1) - nn - 1
   !     k2 = x(node_to_be_est_pump(2))
      else
          node_to_be_est_pump(2) = 
     &        node_to_be_est_pump(1)
      endif

998   continue
      node_to_be_est_pump(1) = 
     &        node_to_be_est_pump(2)
      k1=y(node_to_be_est_pump(1))
      nn=node_to_be_est_pump(1)
      if(y_shift<0) then
        ! Lower
4       do j=1,nmat
          if(nodmat(j,3)==nn) then
            node_to_be_est_pump(2) = nodmat(j,2)
            k2 = y(node_to_be_est_pump(2))
            exit
          elseif(j==nmat) then ! If center node is on the lower boundary
            node_to_be_est_pump(2)=node_to_be_est_pump(1)
            goto 999
          endif
        enddo
        
        ! Node sould larger than searching domain.
        if(k2>k1+y_shift) then
            nn=node_to_be_est_pump(2)
            goto 4
        endif
        
    !    ! Node sould smaller than searching domain.
    !    node_to_be_est_pump(2)=nn
      elseif(y_shift>0) then
        ! Upper
2       do j=1,nmat  
          if(nodmat(j,2)==nn) then
            node_to_be_est_pump(2) = nodmat(j,3)
            k2 = y(node_to_be_est_pump(2))
            exit
          elseif(j==nmat) then ! If center node is on the upper boundary
            node_to_be_est_pump(2)=node_to_be_est_pump(1)
            goto 999
          endif
        enddo
        
        ! Node sould larger than searching domain.
        if(k2<k1+y_shift) then
            nn=node_to_be_est_pump(2)
            goto 2
        endif
        
   !     ! Node sould smaller than searching domain.
   !     node_to_be_est_pump(2)=nn
      endif
      
      node_to_be_est_pump(1)=old_node_to_be_est_pump
999   continue
      ! If node to be estimated is on the prescribed head boundary
        if(kode(node_to_be_est_pump(2))>=1) 
     &   node_to_be_est_pump(2) = node_to_be_est_pump(1)
      
        
      node_to_be_est_pump(1) = node_to_be_est_pump(2)
      node_to_be_est_pump_return = node_to_be_est_pump(1)
      return
      endsubroutine Find_node_to_be_est_pump_2
      
      
      subroutine Jph_node_xy(x,y,nodmat,nmat,nnode,ntpump,
     & maxnhwdata,Jph_node,Jph_node_x,Jph_node_y)
      implicit none
      
      integer nnode,nmat,ntpump,nodmat(nmat,4),maxnhwdata
      real*8 x(nnode),y(nnode),Jph_node(nnode*ntpump,maxnhwdata)
      
      real*8 Jph_node_x(nnode,maxnhwdata),
     & Jph_node_y(nnode,maxnhwdata)
      
      integer i,j,k,m,n
      integer num_count(nnode)
      
      
      ! Jph_node_x
      Jph_node_x(:,:)=0
      num_count(:)=0
      do i=1,nnode
          do j=1,nmat
          if(nodmat(j,2)==i) then
              k=nodmat(j,1)
              do m=1,ntpump
              n=nnode*(m-1)
              Jph_node_x(i,:)=Jph_node_x(i,:)+
     &         (Jph_node(n+i,:)-Jph_node(n+k,:))/(x(i)-x(k))
              enddo
              num_count(i)=num_count(i)+1
              if(num_count(i)==2) exit
          elseif(nodmat(j,1)==i) then
              k=nodmat(j,2)
              do m=1,ntpump
              n=nnode*(m-1)
              Jph_node_x(i,:)=Jph_node_x(i,:)+
     &         (Jph_node(n+i,:)-Jph_node(n+k,:))/(x(i)-x(k))
              enddo
              num_count(i)=num_count(i)+1
              if(num_count(i)==2) exit
          endif
          enddo
      enddo
      do i=1,nnode
          Jph_node_x(i,:)=Jph_node_x(i,:)/num_count(i)
      enddo
      
      ! Jph_node_y
      Jph_node_y(:,:)=0
      num_count(:)=0
      do i=1,nnode
          do j=1,nmat
          if(nodmat(j,3)==i) then
              k=nodmat(j,2)
              do m=1,ntpump
              n=nnode*(m-1)
              Jph_node_y(i,:)=Jph_node_y(i,:)+
     &         (Jph_node(n+i,:)-Jph_node(n+k,:))/(y(i)-y(k))
              enddo
              num_count(i)=num_count(i)+1
              if(num_count(i)==2) exit
          elseif(nodmat(j,2)==i) then
              k=nodmat(j,3)
              do m=1,ntpump
              n=nnode*(m-1)
              Jph_node_y(i,:)=Jph_node_y(i,:)+
     &         (Jph_node(n+i,:)-Jph_node(n+k,:))/(y(i)-y(k))
              enddo
              num_count(i)=num_count(i)+1
              if(num_count(i)==2) exit
          endif
          enddo
      enddo
      do i=1,nnode
          Jph_node_y(i,:)=Jph_node_y(i,:)/num_count(i)
      enddo
      
      
      return
      endsubroutine Jph_node_xy
***************************************************************************
***************************************************************************
      
      subroutine Matrix_EstPump_adjust(Gr,Ns,Nels,Qs,nnode,time,
     & ntpump,p_node,pumpt,Iconv,Qtot,Qin,Qout,Dt)
      !================================================================================!
      ! Adjust AX=B matrix when estimating pumping rate. Yu-Li 2016.05.17              !
      !================================================================================!
      IMPLICIT NONE
      
      INTEGER Nels(Ns),Nnode,Ns,Iconv
      REAL*8 qmult,Qs(Ns),Gr(Nnode),time,Qtot,Qin,Qout,Dt
      
      integer i,n
      
      integer ntpump
      real*8 p_node(nnode*ntpump),tmp_p_node(nnode),pumpt(ntpump)
      
      ! Estimate pumping yuli 2016.05.17
      ! Add estimated pumping rates into B matrix.
      ! Add tmp_p_node into finite element AX=B matrix
      if(ntpump==1) then
          do i=1,nnode*ntpump
            tmp_p_node(i) = p_node(i)
          enddo
      else
          do i=1,ntpump
            if(time-pumpt(i)<1e-7) then
              do n=1,nnode
                tmp_p_node(n)=p_node((i-1)*nnode+n)
              enddo
              exit
            endif
          enddo 
      endif
      
      ! Flux BC
      ! May add flux BC here. Now use source and sink to mimic BC.
      
      ! Source/Sink
      qmult =144
      DO i = 1 , Ns       !number of sources or sinks
          n = Nels(i)     ! n: Node number
          qmult =144 !36. change for node         !144/4  uniformly distribute the source
          Gr(n) = Gr(n) - Qs(i)*qmult   !add sink or source to the node
      ENDDO
      do n=1,nnode
          Gr(n) = Gr(n) + tmp_p_node(n)*qmult
      enddo
      
      ! Mass Balance Calculation
      IF ( Iconv==1 ) THEN
        DO i = 1 , Ns
          Qtot = Qtot - Qs(i)*Dt
          IF ( Qs(i)>0.0 ) THEN
            Qin = Qin - Qs(i)*Dt
          ELSE
            Qout = Qout - Qs(i)*Dt
          ENDIF
        ENDDO
        DO i = 1 , Nnode
          Qtot = Qtot + tmp_p_node(i)*Dt
          IF ( tmp_p_node(i)>0.0 ) THEN
            Qin = Qin + tmp_p_node(i)*Dt
          ELSE
            Qout = Qout + tmp_p_node(i)*Dt
          ENDIF
        ENDDO
      ENDIF
      
      return
      !================================================================================!
      ! Adjust AX=B matrix when estimating pumping rate. Yu-Li 2016.05.17              !
      !================================================================================!
      endsubroutine Matrix_EstPump_adjust
      
      
      subroutine Nearby_Well(x,y,nodmat,nnode,nmat,kode,
     & nnode_pump,node_to_be_est_pump,
     & domain_width)
      !==================================================================================!
      ! Find out nearby nodes whose pumping rates need to be estimated. Yu-Li 2016.06.29 !
      !==================================================================================!
      IMPLICIT NONE
      
      integer i,j,nn
      
      integer k0,k1,k2,k3,k4,k5
      
      INTEGER nnode,nmat,nodmat(nmat,4),kode(nnode)
      REAL*8 x(nnode),y(nnode)
      
      integer nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 x_pump(nnode_pump),y_pump(nnode_pump)
      
      real*8 domain_width
      
      
        ! Center
        k1 = 1
        x_pump(k1) = x(node_to_be_est_pump(k1))
        y_pump(k1) = y(node_to_be_est_pump(k1))
        
        ! Right
        nn=1
        k3 = 3
3       node_to_be_est_pump(k3) = 
     &    node_to_be_est_pump(k1) + nn
        x_pump(k3) = x(node_to_be_est_pump(k3))
        y_pump(k3) = y(node_to_be_est_pump(k3))
        
        ! If center node is on the right boundary
        if(x_pump(k3)<=x_pump(k1)) then
            node_to_be_est_pump(k3) = 
     &        node_to_be_est_pump(k1) + nn -1
            x_pump(k3) = x(node_to_be_est_pump(k3))
            y_pump(k3) = y(node_to_be_est_pump(k3))
            goto 50
        endif
        
        ! Node sould larger than searching domain.
        if(x_pump(k3)<x_pump(k1)+domain_width) then
            nn=nn+1
            goto 3
        endif
        
        ! Left
50      nn=1
        k5 = 5
5       node_to_be_est_pump(k5) = 
     &    node_to_be_est_pump(k1) - nn
        x_pump(k5) = x(node_to_be_est_pump(k5))
        y_pump(k5) = y(node_to_be_est_pump(k5))
        
        ! If center node is on the left boundary
        if(x_pump(k5)>=x_pump(k1)) then
            node_to_be_est_pump(k5) = 
     &        node_to_be_est_pump(k1) + nn -1
            x_pump(k5) = x(node_to_be_est_pump(k5))
            y_pump(k5) = y(node_to_be_est_pump(k5))
            goto 40
        endif
        
        ! Node sould larger than searching domain.
        if(x_pump(k5)>x_pump(k1)-domain_width) then
            nn=nn+1
            goto 5
        endif
        
        ! Lower
40      nn=k1
        k4 = 4
4       do j=1,nmat
          if(nodmat(j,3)==node_to_be_est_pump(nn)) then
            node_to_be_est_pump(k4) = nodmat(j,2)
            x_pump(k4) = x(node_to_be_est_pump(k4))
            y_pump(k4) = y(node_to_be_est_pump(k4))
            exit
          elseif(j==nmat) then ! If center node is on the lower boundary
            node_to_be_est_pump(k4) = 
     &        node_to_be_est_pump(nn)
            x_pump(k4) = x(node_to_be_est_pump(k4))
            y_pump(k4) = y(node_to_be_est_pump(k4))
            goto 20
          endif
        enddo
        
        ! Node sould larger than searching domain.
        if(y_pump(k4)>y_pump(k1)-domain_width) then
            nn=k4
            goto 4
        endif
        
        ! Upper
20      nn=k1
        k2 = 2
2       do j=1,nmat  
          if(nodmat(j,2)==node_to_be_est_pump(nn)) then
            node_to_be_est_pump(k2) = nodmat(j,3)
            x_pump(k2) = x(node_to_be_est_pump(k2))
            y_pump(k2) = y(node_to_be_est_pump(k2))
            exit
          elseif(j==nmat) then ! If center node is on the upper boundary
            node_to_be_est_pump(k2) = 
     &        node_to_be_est_pump(nn)
            x_pump(k2) = x(node_to_be_est_pump(k2))
            y_pump(k2) = y(node_to_be_est_pump(k2))
            goto 999
          endif
        enddo
        
        ! Node sould larger than searching domain.
        if(y_pump(k2)<y_pump(k1)+domain_width) then
            nn=k2
            goto 2
        endif

999   continue
      ! If node to be estimated is on the prescribed head boundary
      do i=1,5
        if(kode(node_to_be_est_pump(i))>=1) 
     &   node_to_be_est_pump(i) = node_to_be_est_pump(1)
      enddo
      
  
      return
      !==================================================================================!
      ! Find out nearby nodes whose pumping rates need to be estimated. Yu-Li 2016.06.29 !
      !==================================================================================!
      endsubroutine Nearby_Well
      
      
      
      subroutine EstPumping(pflag,cxp,cyp,ctp,varp,modelp,
     &pumptCenter, 
     &npdata,lpdata,pdata,pdata_In_pumpt,
     &ntpump,pumpt,tmax)
      !================================================================================!
      ! Read parameter of estimating pumping location and rate.                        !
      ! Estimate pumping yuli 2016.05.17                                               !
      !================================================================================!
      IMPLICIT NONE
      
      integer m,n,i,ii,maxnd
      parameter(maxnd=20000)
      
      ! Prior.con
      integer pflag
      real*8 cxp,cyp,ctp,varp
      integer modelp
      
      ! Hard data
      integer npdata,lpdata(maxnd)
      real*8 pdata(maxnd,2)
      real*8 pdataStart(maxnd),pdataEnd(maxnd)
      integer pdata_In_pumpt(maxnd)
      real*8 tmp_stime(maxnd),tmp_etime(maxnd)
      
      ! Estimated pumping time increment
      integer ntpump
      real*8 pumpt(maxnd),pumptCenter(maxnd),tmax
      
      
      open(777,file='pumpinput.dat')
      
      ! Prior.con
      read(777,*) pflag
      if(pflag/=1) then
          close(777)
          return
      endif
      read(777,*) cxp,cyp,ctp,varp,modelp
      
      ! Hard data (node number)
      ! Pumping rate represents:
      ! pdataStart <= x < pdataEnd
	read(777,*) npdata
      do m=1,npdata
          read(777,*) lpdata(m),pdata(m,2),pdataStart(m),pdataEnd(m)
          pdata(m,1) = lpdata(m)
          if(pdataStart(m)<-0.0000001) pdataStart(m)=0
          if(pdataEnd(m)>tmax) pdataEnd(m)=tmax
      enddo
      
      ! Estimated pumping time increment
      read(777,*) ntpump
      if(ntpump<=1) then
          ntpump=1
          pumpt(1)=tmax
          pumptCenter(1)=tmax/2
          
          ! pdata_In_pumpt
          do m=1,npdata
            pdataStart(m)=0
            pdataEnd(m)=tmax
            pdata_In_pumpt(m)=1
          enddo
      else
        ! Read pumping time increment to be estimated
        ! est. rate represents:
        ! pumpt(n) <= x < pumpt(n+1)
        n=1
        read(777,*) pumpt(n)
        !!!!! pumpt starts from 0
        !if(pumpt(n)<=0.0000001) then
        !  ntpump=ntpump-1
        !  n=n-1
        !endif
        if(pumpt(1)<-0.0000001) then
          pumpt(1)=0
        elseif(pumpt(n)>0.0000001) then
          pumpt(2)=pumpt(n)
          n=n+1
          pumpt(1)=0
          ntpump=ntpump+1
        endif
        
        !do m=1,ntpump-1
        !!!!! pumpt starts from 0
        do m=1,ntpump-2
          n=n+1
          read(777,*) pumpt(n)
          if(pumpt(n)>=tmax) then
              pumpt(n)=tmax
              ntpump=n
              exit
          endif
        enddo
        if(pumpt(n)<tmax) then
          ntpump=ntpump+1
          pumpt(n+1) = tmax
        endif
        
        ! Insert hard data time into pumpt
        do m=1,npdata
          call sorttime(pdataStart(m),pumpt,ntpump,maxnd)
          call sorttime(pdataEnd(m),pumpt,ntpump,maxnd)
        enddo
        
        ! If hard data time belongs to more than one time increment in pumpt,
        ! discretize it.
        do m=1,npdata
          do n=1,ntpump
            if(pdataStart(m)== pumpt(n).and. 
     &         pdataEnd(m)==pumpt(n+1)) then
              ii=0
              exit
            elseif(pdataStart(m)/= pumpt(n).and. 
     &         pdataEnd(m)/=pumpt(n+1)) then
              continue
            else
              ii=0
              do i=n,ntpump
                ii=ii+1
                tmp_stime(ii)=pumpt(i)
                tmp_etime(ii)=pumpt(i+1)
                if(pumpt(i+1)==pdataEnd(m)) exit
              enddo
              exit
            endif
          enddo
          if(ii/=0) then
            pdataStart(m) = tmp_stime(1)
            pdataEnd(m) = tmp_etime(1)
            do i=2,ii
              npdata = npdata + 1
              lpdata(npdata) = lpdata(m)
              pdata(npdata,1) = lpdata(m)
              pdata(npdata,2) = pdata(m,2)
              pdataStart(npdata) = tmp_stime(i)
              pdataEnd(npdata) = tmp_etime(i)
            enddo
          endif
        enddo
        
        ! pdata_In_pumpt
        do m=1,npdata
          do n=1,ntpump
            if(pdataStart(m)== pumpt(n).and. 
     &         pdataEnd(m)==pumpt(n+1)) then
              pdata_In_pumpt(m)=n
              exit
            endif
          enddo
        enddo
        
        !!!!! pumpt starts from 0
        do m=1,ntpump-1
          pumpt(m)=pumpt(m+1)
        enddo
        ntpump=ntpump-1
        !!!!! pumpt starts from 0
        !!!!! above, pumpt starts from 0
        !!!!! below, pumpt starts from >0
        
        
        ! Generate center coordinate of pumping rate increment
        pumptCenter(1)=(pumpt(1)-0)/2+0
        do m=2,ntpump-1
          pumptCenter(m)=
     &           (pumpt(m)-pumpt(m-1))/2+pumpt(m-1)
        enddo
        pumptCenter(ntpump)=(tmax-pumpt(m-1))/2+pumpt(m-1)
      endif
      
      close(777)
      
      return
      !================================================================================!
      ! Read parameter of estimating pumping location and rate.                        !
      ! Estimate pumping yuli 2016.05.17                                               !
      !================================================================================!
      endsubroutine EstPumping
      
      subroutine sample_pump(otime,pms,fortime,nfor,dt,adj,nback,
     *	inversetime,adji,ppp,nts,nts_inv,nnode,nt,NA)
	IMPLICIT NONE	
	integer nus,nback,nfor,nts,nts_inv,nnode,nt
      integer i,j,k,m
	
	real*8 dt,stime,time,dtime1,dtime2,temp,otime
	real*8 pms(nnode,nts_inv),fortime(nfor),inversetime(nback)
	real*8 ppp(nnode,nts),adji(nnode,nts_inv),adj(nnode,nts_inv)
      
      real*8 NA
      
      
      stime=inversetime(1)-otime
	nt=stime/NA
	if(stime>nt*NA) nt=nt+1
	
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
     &dabs(dtime1-dtime2)>(10**-5)*dt) then  ! Yuli corrected 2016.06.10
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
	endsubroutine sample_pump

      