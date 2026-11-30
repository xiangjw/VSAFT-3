      subroutine SensiJfhTransient2(nnode,nelem,nts,nts_inv,maxnhwdata,
     & nodmat,kfltyp,x,y,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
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
	real*8 otime(maxnhwdata)   !yu-li changes from 100 to current number. Should be larger than "numtim".
    
      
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
                  forward=term*fun(Kfltyp,pg,adj,w1,w2)
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forward
               enddo   
            enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine SensiJfhTransient2
!********************************************************************************!
!********************************************************************************!
!*****!	calculate sensitivity array of Jsh (h: Pressure head; S: storage )
	Subroutine SensiJsh(i,nelem,nnode,nt,nts,nts_inv,nus,
     *                	maxnhwdata,dt,nodmat,x,y,ppp,
     *                    pmsic,adji,Jsh,dt_adj)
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
              
              term=ss(n)
              if(avghead<0) term=0.0
              
              w1=x(nodmat(n,2))-x(nodmat(n,1))
              w2=y(nodmat(n,3))-y(nodmat(n,1))
              
              !Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt
              Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt_adj(k)
          enddo !k
      enddo !n
      
	return
	endSubroutine SensiJsh
********************************************************************************
********************************************************************************
      subroutine SensiJfhSteady(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,Jfh,pms,adj_f,i,nus,nts_inv)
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
               
          ! Sensitivity dh/dlnf = -K(h)*del(adj)*del(h+z)
          Jfh(n,i)=term*fun(Kfltyp,pg,adj,w1,w2)
      enddo
                 
      
      return
      endsubroutine SensiJfhSteady
!********************************************************************************!
!********************************************************************************! 
      ! Solve spatial integral of del(adj)*del(h+z)
      real*8 function fun(nvar,pg,adj,w1,w2)
	IMPLICIT NONE
      real*8 pg(8),adj(8),H1,H2,H3,H4,H5,H6,H7,H8
      real*8 F1,F2,F3,F4,F5,F6,F7,F8,w1,w2,w3
      real*8 K,tmp
	integer nvar
      H1=pg(1)
      H2=pg(2)
      H3=pg(3)
      H4=pg(4)
    
      F1=adj(1)
      F2=adj(2)
      F3=adj(3)
      F4=adj(4)
      K=1.
* The following code is courtesy of Mathematica 3.0
*
* FortranForm[Integrate[fun,{x,-1,1},{y,-1,1},{z,-1,1}]]
*	
	!if((nvar.ne.2) .and. (nvar.ne.3) ) then ! Should be 1 and 2? yu-li 2016.02.21 ==Need to be check==
	if((nvar.ne.1) .and. (nvar.ne.2) ) then ! Should be 1 and 2? yu-li 2016.02.21 ==Need to be check==
      tmp=(0.3333333333333333*f1*h1*w1)/w2 + 
     -  (0.16666666666666666*f2*h1*w1)/w2 - 
     -  (0.16666666666666666*f3*h1*w1)/w2 - 
     -  (0.3333333333333333*f4*h1*w1)/w2 + 
     -  (0.16666666666666666*f1*h2*w1)/w2 + 
     -  (0.3333333333333333*f2*h2*w1)/w2 - 
     -  (0.3333333333333333*f3*h2*w1)/w2 - 
     -  (0.16666666666666666*f4*h2*w1)/w2 - 
     -  (0.16666666666666666*f1*h3*w1)/w2 - 
     -  (0.3333333333333333*f2*h3*w1)/w2 + 
     -  (0.3333333333333333*f3*h3*w1)/w2 + 
     -  (0.16666666666666666*f4*h3*w1)/w2 - 
     -  (0.3333333333333333*f1*h4*w1)/w2 - 
     -  (0.16666666666666666*f2*h4*w1)/w2 + 
     -  (0.16666666666666666*f3*h4*w1)/w2 + 
     -  (0.3333333333333333*f4*h4*w1)/w2 + 
     -  (0.3333333333333333*f1*h1*w2)/w1 - 
     -  (0.3333333333333333*f2*h1*w2)/w1 - 
     -  (0.16666666666666669*f3*h1*w2)/w1 + 
     -  (0.16666666666666669*f4*h1*w2)/w1 - 
     -  (0.3333333333333333*f1*h2*w2)/w1 + 
     -  (0.3333333333333333*f2*h2*w2)/w1 + 
     -  (0.16666666666666669*f3*h2*w2)/w1 - 
     -  (0.16666666666666669*f4*h2*w2)/w1 - 
     -  (0.16666666666666669*f1*h3*w2)/w1 + 
     -  (0.16666666666666669*f2*h3*w2)/w1 + 
     -  (0.3333333333333333*f3*h3*w2)/w1 - 
     -  (0.3333333333333333*f4*h3*w2)/w1 + 
     -  (0.16666666666666669*f1*h4*w2)/w1 - 
     -  (0.16666666666666669*f2*h4*w2)/w1 - 
     -  (0.3333333333333333*f3*h4*w2)/w1 + 
     -  (0.3333333333333333*f4*h4*w2)/w1
	else
	tmp=-0.5*f1*w1 - 0.5*f2*w1 + 0.5*f3*w1 + 
     -  0.5*f4*w1 + (0.3333333333333333*f1*h1*w1)/w2 + 
     -  (0.16666666666666666*f2*h1*w1)/w2 - 
     -  (0.16666666666666666*f3*h1*w1)/w2 - 
     -  (0.3333333333333333*f4*h1*w1)/w2 + 
     -  (0.16666666666666666*f1*h2*w1)/w2 + 
     -  (0.3333333333333333*f2*h2*w1)/w2 - 
     -  (0.3333333333333333*f3*h2*w1)/w2 - 
     -  (0.16666666666666666*f4*h2*w1)/w2 - 
     -  (0.16666666666666666*f1*h3*w1)/w2 - 
     -  (0.3333333333333333*f2*h3*w1)/w2 + 
     -  (0.3333333333333333*f3*h3*w1)/w2 + 
     -  (0.16666666666666666*f4*h3*w1)/w2 - 
     -  (0.3333333333333333*f1*h4*w1)/w2 - 
     -  (0.16666666666666666*f2*h4*w1)/w2 + 
     -  (0.16666666666666666*f3*h4*w1)/w2 + 
     -  (0.3333333333333333*f4*h4*w1)/w2 + 
     -  (0.3333333333333333*f1*h1*w2)/w1 - 
     -  (0.3333333333333333*f2*h1*w2)/w1 - 
     -  (0.16666666666666669*f3*h1*w2)/w1 + 
     -  (0.16666666666666669*f4*h1*w2)/w1 - 
     -  (0.3333333333333333*f1*h2*w2)/w1 + 
     -  (0.3333333333333333*f2*h2*w2)/w1 + 
     -  (0.16666666666666669*f3*h2*w2)/w1 - 
     -  (0.16666666666666669*f4*h2*w2)/w1 - 
     -  (0.16666666666666669*f1*h3*w2)/w1 + 
     -  (0.16666666666666669*f2*h3*w2)/w1 + 
     -  (0.3333333333333333*f3*h3*w2)/w1 - 
     -  (0.3333333333333333*f4*h3*w2)/w1 + 
     -  (0.16666666666666669*f1*h4*w2)/w1 - 
     -  (0.16666666666666669*f2*h4*w2)/w1 - 
     -  (0.3333333333333333*f3*h4*w2)/w1 + 
     -  (0.3333333333333333*f4*h4*w2)/w1
		endif
c      print*,H1,H2,H3,H4,H5,H6,H7,H8
c      print*,'*********************'
c      print*,F1,F2,F3,F4,F5,F6,F7,F8
c      print*,'---------------------'
c      print*,fun
c      print*,'&&&&&&&&&&&&&&&&&&&&&'
c      stop
      fun=-tmp
      return
      endfunction fun
!**********************************************************************************
!**********************************************************************************
      !This function calculates spatial integral term of Jsh
      real*8 function sun(pg,adj,w1,w2)
	implicit none
      real*8 pg(4),adj(4),H1,H2,H3,H4,H5,H6,H7,H8
      real*8 F1,F2,F3,F4,F5,F6,F7,F8,w1,w2
      real*8 K,tmp
      H1=pg(1)
      H2=pg(2)
      H3=pg(3)
      H4=pg(4)
      F1=adj(1)
      F2=adj(2)
      F3=adj(3)
      F4=adj(4)
      tmp=0.444444*f1*h1 + 0.222222*f2*h1 + 0.111111*f3*h1 + 
     *0.222222*f4*h1 + 0.222222*f1*h2 + 0.444444*f2*h2 + 
     *0.222222* f3* h2 + 0.111111* f4* h2 +0.111111* f1* h3 +
     * 0.222222* f2* h3 + 0.444444* f3* h3 + 0.222222* f4* h3 + 
     *0.222222* f1* h4 + 0.111111* f2* h4 + 0.222222* f3* h4 + 
     *0.444444 *f4* h4
	sun = w1*w2/4*tmp	
	return
      end
********************************************************************************
********************************************************************************
      subroutine SumJfh2(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,5)
      real*8 Jfh(nelem,nhwdata),Jfh_zone(nmat,nhwdata)
      
      integer i,j,MatGridNum
      
      
      do i=1,nhwdata
          do j=1,nmat 
              Jfh_zone(j,i)=0.
          enddo
      enddo
          
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = nodmat(j,5)
              Jfh_zone(MatGridNum,i) =  
     c        Jfh_zone(MatGridNum,i) + Jfh(j,i)
          enddo
      enddo
      
      return
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      endsubroutine