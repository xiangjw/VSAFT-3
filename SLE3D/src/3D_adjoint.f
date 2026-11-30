
      subroutine SensiJfhTransient2_3D(nnode,nelem,nts,nts_inv,
     & maxnhwdata,
     & nodmat,kfltyp,x,y,z,dt,Jfh,pmsic,lochdata,ntt,kk,adj_f,
     & inversetime,ppp,adji,ne,la,otime,nus,dt_adj)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,nts,nts_inv,maxnhwdata
	integer nus,Nodmat(Nelem,9)
	integer i,j,k,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),z(NNODE),avghead,xk,fun_brick
	real*8 dqdf,FORWARDW

      REAL*8 w1,w2,w3,dt,dt_adj(ntt)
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
               !w1=x(nodmat(n,2))-x(nodmat(n,1))
               !w2=y(nodmat(n,4))-y(nodmat(n,1))
               w1=x(nodmat(n,2))-x(nodmat(n,1))
               w2=y(nodmat(n,5))-y(nodmat(n,1))
               w3=z(nodmat(n,4))-z(nodmat(n,1))

               !back=term*fun(Kfltyp,pg,adj,w1,w2)
               back=term*fun_brick(pg,adj,w1,w2,w3)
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
                  !forward=term*fun(Kfltyp,pg,adj,w1,w2)
                  forward=term*fun_brick(pg,adj,w1,w2,w3)
                  
                  Jfh(n,ne)=Jfh(n,ne)+dt_adj(k)*forward
               enddo   
            enddo   ! End of do n = 1, nelem
      
      return
      endsubroutine
!*****!	calculate sensitivity array of Jsh (h: Pressure head; S: storage )
	Subroutine SensiJsh_3D(i,nelem,nnode,nt,nts,nts_inv,nus,
     *                	maxnhwdata,dt,nodmat,x,y,z,ppp,
     *                    pmsic,adji,Jsh,dt_adj)
	use material
	implicit none
	integer i,nelem,nnode,nts,nts_inv,maxnhwdata,nus
	integer Nodmat(Nelem,9),nt
	real*8 ppp(nnode,nts),pmsic(nnode),dt,dt_adj(nt)
	real*8 pg(8),adj(8),adji(nnode,nts_inv)
	real*8 Jsh(nelem,maxnhwdata)
	real*8 x(nnode),y(nnode),z(nnode)
	real*8 sun_3D,w1,w2,w3,term,avghead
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
              
              !w1=x(nodmat(n,2))-x(nodmat(n,1))
              !w2=y(nodmat(n,4))-y(nodmat(n,1))
              w1=x(nodmat(n,2))-x(nodmat(n,1))
              w2=y(nodmat(n,5))-y(nodmat(n,1))
              w3=z(nodmat(n,4))-z(nodmat(n,1))
              
              !Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt
              !Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt_adj(k)
              Jsh(n,i)=Jsh(n,i)-term*sun_3D(pg,adj,w1,w2,w3)*dt_adj(k)
          enddo !k
      enddo !n
      
	return
	endSubroutine
!********************************************************************************!
!********************************************************************************! 
      subroutine SensiJfhSteady_3D(nnode,nelem,maxnhwdata,nodmat,kfltyp,
     & x,y,z,Jfh,pms,adj_f,i,nus,nts_inv)
      use material
	IMPLICIT NONE
      
      integer nnode,nelem,maxnhwdata
	integer nus,Nodmat(Nelem,9),nts_inv
	integer i,j,n,m
	INTEGER kfltyp
	real*8 x(NNODE),y(NNODE),z(NNODE),avghead,xk,fun_brick
	real*8 dqdf

      REAL*8 w1,w2,w3
      real*8 pg(8),adj(8)

      real*8 Jfh(nelem,maxnhwdata),term,dhdf
      real*8 Jfw(nelem,maxnhwdata)
      real*8 pms(nnode,nts_inv)
	real*8 adj_f(nnode,nts_inv)

	! Tetrahedron variables
	real*8 a(4),b(4),c(4),d(4)
	real*8 vol,fun_tetra
	integer ng(8)

	! Prism variables
	real*8 bi(3),ci(3),area
	real*8 fun_prism
      
      
      do n=1,nelem
          ! Yu-Li 2016.01.11 Separate material and computational grid start.
          !m = nodmat(n,9)
          m = n
          ! Yu-Li 2016.01.11 Separate material and computational grid end.
          
          nus=8
          do j=1,nus
              ng(j)=nodmat(n,j)
          enddo
          
          nus=8
          IF(ng(7).EQ.ng(6)) NUS=6
          IF(ng(5).EQ.ng(4)) NUS=4
          
          avghead=0.
          do j=1,nus
              avghead=avghead+pms(ng(j),1)
              pg(j)=pms(ng(j),1)
              adj(j)=adj_f(ng(j),1)
          enddo
          avghead=avghead/real(nus)
          term=xk(avghead,m,1) ! Kx(h)
          
          if(nus==8) then
              ! Brick
              !w1=x(nodmat(n,2))-x(nodmat(n,1))
              !w2=y(nodmat(n,4))-y(nodmat(n,1))
              w1=x(ng(2))-x(ng(1))
              w2=y(ng(5))-y(ng(1))
              w3=z(ng(4))-z(ng(1))
               
              ! Sensitivity dh/dlnf = -K(h)*del(adj)*del(h+z)
              !Jfh(n,i)=term*fun(Kfltyp,pg,adj,w1,w2)
              Jfh(n,i)=term*fun_brick(pg,adj,w1,w2,w3)
          elseif(nus==6) then
              ! Prism
              !call prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)
              !Jfh(n,i)=term*fun_prism(bi,ci,area,w2,pg,adj)
          elseif(nus==4) then
              ! Tetrahedron
              !call Tetraparameters(x,y,z,ng,a,b,c,d,vol,nnode)
              !Jfh(n,i)=term*fun_tetra(a,b,c,d,adj,pg,vol)
          endif
      enddo
                 
      
      return
      endsubroutine
      
      real*8 function fun_brick(pg,adj,w1,w2,w3)
      real*8 pg(8),adj(8),H1,H2,H3,H4,H5,H6,H7,H8
      real*8 F1,F2,F3,F4,F5,F6,F7,F8,w1,w2,w3
      real*8 K,tmp
      H1=pg(1)
      H2=pg(2)
      H3=pg(3)
      H4=pg(4)
      H5=pg(5)
      H6=pg(6)
      H7=pg(7)
      H8=pg(8)
      F1=adj(1)
      F2=adj(2)
      F3=adj(3)
      F4=adj(4)
      F5=adj(5)
      F6=adj(6)
      F7=adj(7)
      F8=adj(8)
      K=1.
* The following code is courtesy of Mathematica 3.0
*
* FortranForm[Integrate[fun,{x,-1,1},{y,-1,1},{z,-1,1}]]
*
      tmp=-(F1*K*w1*w2)/4. - (F2*K*w1*w2)/4. + 
     -  (F3*K*w1*w2)/4. + (F4*K*w1*w2)/4. - (F5*K*w1*w2)/4. - 
     -  (F6*K*w1*w2)/4. + (F7*K*w1*w2)/4. + (F8*K*w1*w2)/4. + 
     -  (F1*H1*K*w1*w2)/(9.*w3) + (F2*H1*K*w1*w2)/(18.*w3) - 
     -  (F3*H1*K*w1*w2)/(18.*w3) - (F4*H1*K*w1*w2)/(9.*w3) + 
     -  (F5*H1*K*w1*w2)/(18.*w3) + (F6*H1*K*w1*w2)/(36.*w3) - 
     -  (F7*H1*K*w1*w2)/(36.*w3) - (F8*H1*K*w1*w2)/(18.*w3) + 
     -  (F1*H2*K*w1*w2)/(18.*w3) + (F2*H2*K*w1*w2)/(9.*w3) - 
     -  (F3*H2*K*w1*w2)/(9.*w3) - (F4*H2*K*w1*w2)/(18.*w3) + 
     -  (F5*H2*K*w1*w2)/(36.*w3) + (F6*H2*K*w1*w2)/(18.*w3) - 
     -  (F7*H2*K*w1*w2)/(18.*w3) - (F8*H2*K*w1*w2)/(36.*w3) - 
     -  (F1*H3*K*w1*w2)/(18.*w3) - (F2*H3*K*w1*w2)/(9.*w3) + 
     -  (F3*H3*K*w1*w2)/(9.*w3) + (F4*H3*K*w1*w2)/(18.*w3) - 
     -  (F5*H3*K*w1*w2)/(36.*w3) - (F6*H3*K*w1*w2)/(18.*w3) + 
     -  (F7*H3*K*w1*w2)/(18.*w3) + (F8*H3*K*w1*w2)/(36.*w3) - 
     -  (F1*H4*K*w1*w2)/(9.*w3) - (F2*H4*K*w1*w2)/(18.*w3) + 
     -  (F3*H4*K*w1*w2)/(18.*w3) + (F4*H4*K*w1*w2)/(9.*w3) - 
     -  (F5*H4*K*w1*w2)/(18.*w3) - (F6*H4*K*w1*w2)/(36.*w3) + 
     -  (F7*H4*K*w1*w2)/(36.*w3) + (F8*H4*K*w1*w2)/(18.*w3) + 
     -  (F1*H5*K*w1*w2)/(18.*w3) + (F2*H5*K*w1*w2)/(36.*w3) - 
     -  (F3*H5*K*w1*w2)/(36.*w3) - (F4*H5*K*w1*w2)/(18.*w3) + 
     -  (F5*H5*K*w1*w2)/(9.*w3) + (F6*H5*K*w1*w2)/(18.*w3) - 
     -  (F7*H5*K*w1*w2)/(18.*w3) - (F8*H5*K*w1*w2)/(9.*w3) + 
     -  (F1*H6*K*w1*w2)/(36.*w3) + (F2*H6*K*w1*w2)/(18.*w3) - 
     -  (F3*H6*K*w1*w2)/(18.*w3) - (F4*H6*K*w1*w2)/(36.*w3) + 
     -  (F5*H6*K*w1*w2)/(18.*w3) + (F6*H6*K*w1*w2)/(9.*w3) - 
     -  (F7*H6*K*w1*w2)/(9.*w3) - (F8*H6*K*w1*w2)/(18.*w3) - 
     -  (F1*H7*K*w1*w2)/(36.*w3) - (F2*H7*K*w1*w2)/(18.*w3) + 
     -  (F3*H7*K*w1*w2)/(18.*w3) + (F4*H7*K*w1*w2)/(36.*w3) - 
     -  (F5*H7*K*w1*w2)/(18.*w3) - (F6*H7*K*w1*w2)/(9.*w3) + 
     -  (F7*H7*K*w1*w2)/(9.*w3) + (F8*H7*K*w1*w2)/(18.*w3) - 
     -  (F1*H8*K*w1*w2)/(18.*w3) - (F2*H8*K*w1*w2)/(36.*w3) + 
     -  (F3*H8*K*w1*w2)/(36.*w3) + (F4*H8*K*w1*w2)/(18.*w3) - 
     -  (F5*H8*K*w1*w2)/(9.*w3) - (F6*H8*K*w1*w2)/(18.*w3) + 
     -  (F7*H8*K*w1*w2)/(18.*w3) + (F8*H8*K*w1*w2)/(9.*w3) + 
     -  (F1*H1*K*w1*w3)/(9.*w2) + (F2*H1*K*w1*w3)/(18.*w2) + 
     -  (F3*H1*K*w1*w3)/(36.*w2) + (F4*H1*K*w1*w3)/(18.*w2) - 
     -  (F5*H1*K*w1*w3)/(9.*w2) - (F6*H1*K*w1*w3)/(18.*w2) - 
     -  (F7*H1*K*w1*w3)/(36.*w2) - (F8*H1*K*w1*w3)/(18.*w2) + 
     -  (F1*H2*K*w1*w3)/(18.*w2) + (F2*H2*K*w1*w3)/(9.*w2) + 
     -  (F3*H2*K*w1*w3)/(18.*w2) + (F4*H2*K*w1*w3)/(36.*w2) - 
     -  (F5*H2*K*w1*w3)/(18.*w2) - (F6*H2*K*w1*w3)/(9.*w2) - 
     -  (F7*H2*K*w1*w3)/(18.*w2) - (F8*H2*K*w1*w3)/(36.*w2) + 
     -  (F1*H3*K*w1*w3)/(36.*w2) + (F2*H3*K*w1*w3)/(18.*w2) + 
     -  (F3*H3*K*w1*w3)/(9.*w2) + (F4*H3*K*w1*w3)/(18.*w2) - 
     -  (F5*H3*K*w1*w3)/(36.*w2) - (F6*H3*K*w1*w3)/(18.*w2) - 
     -  (F7*H3*K*w1*w3)/(9.*w2) - (F8*H3*K*w1*w3)/(18.*w2) + 
     -  (F1*H4*K*w1*w3)/(18.*w2) + (F2*H4*K*w1*w3)/(36.*w2) + 
     -  (F3*H4*K*w1*w3)/(18.*w2) + (F4*H4*K*w1*w3)/(9.*w2) - 
     -  (F5*H4*K*w1*w3)/(18.*w2) - (F6*H4*K*w1*w3)/(36.*w2) - 
     -  (F7*H4*K*w1*w3)/(18.*w2) - (F8*H4*K*w1*w3)/(9.*w2) - 
     -  (F1*H5*K*w1*w3)/(9.*w2) - (F2*H5*K*w1*w3)/(18.*w2) - 
     -  (F3*H5*K*w1*w3)/(36.*w2) - (F4*H5*K*w1*w3)/(18.*w2) + 
     -  (F5*H5*K*w1*w3)/(9.*w2) + (F6*H5*K*w1*w3)/(18.*w2) + 
     -  (F7*H5*K*w1*w3)/(36.*w2) + (F8*H5*K*w1*w3)/(18.*w2) - 
     -  (F1*H6*K*w1*w3)/(18.*w2) - (F2*H6*K*w1*w3)/(9.*w2) - 
     -  (F3*H6*K*w1*w3)/(18.*w2) - (F4*H6*K*w1*w3)/(36.*w2) + 
     -  (F5*H6*K*w1*w3)/(18.*w2) + (F6*H6*K*w1*w3)/(9.*w2) + 
     -  (F7*H6*K*w1*w3)/(18.*w2) + (F8*H6*K*w1*w3)/(36.*w2) - 
     -  (F1*H7*K*w1*w3)/(36.*w2) - (F2*H7*K*w1*w3)/(18.*w2) - 
     -  (F3*H7*K*w1*w3)/(9.*w2) - (F4*H7*K*w1*w3)/(18.*w2) + 
     -  (F5*H7*K*w1*w3)/(36.*w2) + (F6*H7*K*w1*w3)/(18.*w2) + 
     -  (F7*H7*K*w1*w3)/(9.*w2) + (F8*H7*K*w1*w3)/(18.*w2) - 
     -  (F1*H8*K*w1*w3)/(18.*w2) - (F2*H8*K*w1*w3)/(36.*w2) - 
     -  (F3*H8*K*w1*w3)/(18.*w2) - (F4*H8*K*w1*w3)/(9.*w2) + 
     -  (F5*H8*K*w1*w3)/(18.*w2) + (F6*H8*K*w1*w3)/(36.*w2) + 
     -  (F7*H8*K*w1*w3)/(18.*w2) + (F8*H8*K*w1*w3)/(9.*w2) + 
     -  (F1*H1*K*w2*w3)/(9.*w1) - (F2*H1*K*w2*w3)/(9.*w1) - 
     -  (F3*H1*K*w2*w3)/(18.*w1) + (F4*H1*K*w2*w3)/(18.*w1) + 
     -  (F5*H1*K*w2*w3)/(18.*w1) - (F6*H1*K*w2*w3)/(18.*w1) - 
     -  (F7*H1*K*w2*w3)/(36.*w1) + (F8*H1*K*w2*w3)/(36.*w1) - 
     -  (F1*H2*K*w2*w3)/(9.*w1) + (F2*H2*K*w2*w3)/(9.*w1) + 
     -  (F3*H2*K*w2*w3)/(18.*w1) - (F4*H2*K*w2*w3)/(18.*w1) - 
     -  (F5*H2*K*w2*w3)/(18.*w1) + (F6*H2*K*w2*w3)/(18.*w1) + 
     -  (F7*H2*K*w2*w3)/(36.*w1) - (F8*H2*K*w2*w3)/(36.*w1) - 
     -  (F1*H3*K*w2*w3)/(18.*w1) + (F2*H3*K*w2*w3)/(18.*w1) + 
     -  (F3*H3*K*w2*w3)/(9.*w1) - (F4*H3*K*w2*w3)/(9.*w1) - 
     -  (F5*H3*K*w2*w3)/(36.*w1) + (F6*H3*K*w2*w3)/(36.*w1) + 
     -  (F7*H3*K*w2*w3)/(18.*w1) - (F8*H3*K*w2*w3)/(18.*w1) + 
     -  (F1*H4*K*w2*w3)/(18.*w1) - (F2*H4*K*w2*w3)/(18.*w1) - 
     -  (F3*H4*K*w2*w3)/(9.*w1) + (F4*H4*K*w2*w3)/(9.*w1) + 
     -  (F5*H4*K*w2*w3)/(36.*w1) - (F6*H4*K*w2*w3)/(36.*w1) - 
     -  (F7*H4*K*w2*w3)/(18.*w1) + (F8*H4*K*w2*w3)/(18.*w1) + 
     -  (F1*H5*K*w2*w3)/(18.*w1) - (F2*H5*K*w2*w3)/(18.*w1) - 
     -  (F3*H5*K*w2*w3)/(36.*w1) + (F4*H5*K*w2*w3)/(36.*w1) + 
     -  (F5*H5*K*w2*w3)/(9.*w1) - (F6*H5*K*w2*w3)/(9.*w1) - 
     -  (F7*H5*K*w2*w3)/(18.*w1) + (F8*H5*K*w2*w3)/(18.*w1) - 
     -  (F1*H6*K*w2*w3)/(18.*w1) + (F2*H6*K*w2*w3)/(18.*w1) + 
     -  (F3*H6*K*w2*w3)/(36.*w1) - (F4*H6*K*w2*w3)/(36.*w1) - 
     -  (F5*H6*K*w2*w3)/(9.*w1) + (F6*H6*K*w2*w3)/(9.*w1) + 
     -  (F7*H6*K*w2*w3)/(18.*w1) - (F8*H6*K*w2*w3)/(18.*w1) - 
     -  (F1*H7*K*w2*w3)/(36.*w1) + (F2*H7*K*w2*w3)/(36.*w1) + 
     -  (F3*H7*K*w2*w3)/(18.*w1) - (F4*H7*K*w2*w3)/(18.*w1) - 
     -  (F5*H7*K*w2*w3)/(18.*w1) + (F6*H7*K*w2*w3)/(18.*w1) + 
     -  (F7*H7*K*w2*w3)/(9.*w1) - (F8*H7*K*w2*w3)/(9.*w1) + 
     -  (F1*H8*K*w2*w3)/(36.*w1) - (F2*H8*K*w2*w3)/(36.*w1) - 
     -  (F3*H8*K*w2*w3)/(18.*w1) + (F4*H8*K*w2*w3)/(18.*w1) + 
     -  (F5*H8*K*w2*w3)/(18.*w1) - (F6*H8*K*w2*w3)/(18.*w1) - 
     -  (F7*H8*K*w2*w3)/(9.*w1) + (F8*H8*K*w2*w3)/(9.*w1)
c      print*,H1,H2,H3,H4,H5,H6,H7,H8
c      print*,'*********************'
c      print*,F1,F2,F3,F4,F5,F6,F7,F8
c      print*,'---------------------'
c      print*,fun
c      print*,'&&&&&&&&&&&&&&&&&&&&&'
c      stop
      fun_brick=-tmp
      return
      end
	!This function calculates spatial integral term  of Jhs
      real*8 function sun_3D(pg,adj,w1,w2,w3)
	implicit none
      real*8 pg(8),adj(8),H1,H2,H3,H4,H5,H6,H7,H8
      real*8 F1,F2,F3,F4,F5,F6,F7,F8,w1,w2,w3
      real*8 K,tmp
      H1=pg(1)
      H2=pg(2)
      H3=pg(3)
      H4=pg(4)
      H5=pg(5)
      H6=pg(6)
      H7=pg(7)
      H8=pg(8)
      F1=adj(1)
      F2=adj(2)
      F3=adj(3)
      F4=adj(4)
      F5=adj(5)
      F6=adj(6)
      F7=adj(7)
      F8=adj(8)
	tmp=(8*F1*H1)/27. + (4*F2*H1)/27. + (2*F3*H1)/27. + 
     -  (4*F4*H1)/27. + (4*F5*H1)/27. + (2*F6*H1)/27. + 
     -  (F7*H1)/27. + (2*F8*H1)/27. + (4*F1*H2)/27. + 
     -  (8*F2*H2)/27. + (4*F3*H2)/27. + (2*F4*H2)/27. + 
     -  (2*F5*H2)/27. + (4*F6*H2)/27. + (2*F7*H2)/27. + 
     -  (F8*H2)/27. + (2*F1*H3)/27. + (4*F2*H3)/27. + 
     -  (8*F3*H3)/27. + (4*F4*H3)/27. + (F5*H3)/27. + 
     -  (2*F6*H3)/27. + (4*F7*H3)/27. + (2*F8*H3)/27. + 
     -  (4*F1*H4)/27. + (2*F2*H4)/27. + (4*F3*H4)/27. + 
     -  (8*F4*H4)/27. + (2*F5*H4)/27. + (F6*H4)/27. + 
     -  (2*F7*H4)/27. + (4*F8*H4)/27. + (4*F1*H5)/27. + 
     -  (2*F2*H5)/27. + (F3*H5)/27. + (2*F4*H5)/27. + 
     -  (8*F5*H5)/27. + (4*F6*H5)/27. + (2*F7*H5)/27. + 
     -  (4*F8*H5)/27. + (2*F1*H6)/27. + (4*F2*H6)/27. + 
     -  (2*F3*H6)/27. + (F4*H6)/27. + (4*F5*H6)/27. + 
     -  (8*F6*H6)/27. + (4*F7*H6)/27. + (2*F8*H6)/27. + 
     -  (F1*H7)/27. + (2*F2*H7)/27. + (4*F3*H7)/27. + 
     -  (2*F4*H7)/27. + (2*F5*H7)/27. + (4*F6*H7)/27. + 
     -  (8*F7*H7)/27. + (4*F8*H7)/27. + (2*F1*H8)/27. + 
     -  (F2*H8)/27. + (2*F3*H8)/27. + (4*F4*H8)/27. + 
     -  (4*F5*H8)/27. + (2*F6*H8)/27. + (4*F7*H8)/27. + 
     -  (8*F8*H8)/27.
	sun_3D = w1*w2*w3/8*tmp	
	return
	end
      subroutine SumJfh2_3D(nhwdata,maxnhwdata,nmat,nelem,
     & ndb,nodmat,Jfh,Jfh_zone)
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      implicit none
      
      integer nhwdata,maxnhwdata,nmat,nelem,ndb,Nodmat(Nelem,9)
      real*8 Jfh(nelem,nhwdata),Jfh_zone(nmat,nhwdata)
      
      integer i,j,MatGridNum
      
      
      do i=1,nhwdata
          do j=1,nmat 
              Jfh_zone(j,i)=0.
          enddo
      enddo
          
      do i=1,nhwdata
          do j=1, nelem
              MatGridNum = nodmat(j,9)
              Jfh_zone(MatGridNum,i) =  
     c        Jfh_zone(MatGridNum,i) + Jfh(j,i)
          enddo
      enddo
      
      return
      !================================================================================!
      ! Calculate Steady/Transient Jfh_zone by summing up Jfh.                         !
      !================================================================================!
      endsubroutine
