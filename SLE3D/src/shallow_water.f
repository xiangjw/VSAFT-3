      subroutine ShallowWater1(Gl,Gr,its,mband,nnode,
     & p,p_curent,ppp,kstdy,dt,x,y,river,nriver,kode,
     & Q_river,Q1_river,QQQ_river)
      implicit none
      
      integer i,j,k,n
      
      integer its,nnode,Mband,kstdy,kode(nnode)
      real*8 Gl(2*nriver,mband),Gr(2*nriver),
     & p(nnode),p_curent(nnode),ppp(nnode),dt,
     & x(nnode),y(nnode),z(nnode),
     & Q_river(nriver),Q1_river(nriver),QQQ_river(nriver)
      
      integer nriver,river(nriver)
      
      integer ng(2)
      real*8 dist,xif
      
      ! Manning/s equation
      real*8 pg(2),Qg(2),B(2),A(2),mn(2),Sf,R,
     & p1(2),Q1(2),B1(2),A1(2),Sf1,
     & mn0,B0,g,
     & A_avg,B_avg,mn_avg,Q_avg,
     & A1_avg
      
      real*8 dBdh(2),dCdh(2),dCdQ(2),dvQdh(2),dndh(2),
     & dSfdh(2),gAd_dh(2),gdAdh_(2),dMdh(2),dndQ(2),
     & dSfdQ(2),dQdt(2),dvQdQ(2),gAd_dQ(2),dMdQ(2)
      
      real*8 ra(2),da(2,4),C,M
      
      
      Xif=1!0.55 ! 0.55<Xif<0.6 is recommended for the stability and accuracy.
      
      !if(nriver==0) return
      if(its/=2) return ! Only Newton Raphson is implemented
      
      ! Saint Venant Equation
      ! 1-D shallow water equation
      ! 
      ! Finite Difference Preissmann Scheme
      ! How about use Abbott and Ionescu Scheme?
      ! Preissmann scheme has advantages over Abbott-Ionescu scheme 
      ! since it allows non-equidistant grids. 
      ! Both of them cannot deal with the transcritical flow well.
      do i=1,nriver-1
          
          mn0=0.015 ! Manning's roughness n
          B0=1 ! river width
          
          !!! Add unit check
          g=9.8 ! gravity m/s2
          do j=1,2
              ng(j)=river(i+j-1)  ! node number
              mn(j)=mn0
              
              ! Future time step
              pg(j)=p(ng(j))      ! pressure head
              Qg(j)=Q_river(ng(j)) ! Flow rate
              !Hg(j)=p(ng(j))+z(ng(j)) ! Total head
              B(j)=B0
              A(j)=pg(j)*B(j)
              
              ! Current time step
              p1(j)=p_curent(ng(j))
              Q1(j)=Q1_river(ng(j))
              B1(j)=B0
              A1(j)=p1(j)*B1(j)
          enddo
          
          ! Length
    !     dist=sqrt((x(ng(2))-x(ng(1)))**2+
    ! & ((y(ng(2))-y(ng(1)))**2+((z(ng(2))-z(ng(1)))**2)))
          dist=sqrt((x(ng(2))-x(ng(1)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(1)))**2)
          
!---------! Friction slope by Manning's eq.
          mn_avg=(mn(1)+mn(2))/2
          
          A1_avg=(A1(1)+A1(2))/2 ! Avg cross section area
          B_avg=(B1(1)+B1(2))/2
          R=A1_avg/B_avg
          Q_avg=(Q1(1)+Q1(2))/2
          Sf1=mn_avg**2*abs(Q_avg)*Q_avg/A1_avg**2/R**(4/3)
          
          A_avg=(A(1)+A(2))/2 ! Avg cross section area
          B_avg=(B(1)+B(2))/2
          R=A_avg/B_avg
          Q_avg=(Qg(1)+Qg(2))/2
          Sf=mn_avg**2*abs(Q_avg)*Q_avg/A_avg**2/R**(4/3)
          
!---------! Newton Raphson
          !!! Left hand side matrix !!!
          ! Compute d(.)/dh and d(.)/dQ
          ! C: Continuity equation
          ! dA/dt
          if(kstdy==0) then
              dCdh(1)=dist/2/dt*B(1)
              dCdh(2)=dist/2/dt*B(2)
          else
              dCdh(1)=0
              dCdh(2)=0
          endif
          
          ! dQ/dx
          dCdQ(1)=-xif
          dCdQ(2)=xif
          
          ! M: Momentum equation
          ! dvQ/dx
          dvQdh(1)=Qg(1)**2*B(1)/A(1)**2
          dvQdh(2)=-Qg(2)**2*B(2)/A(2)**2
          
          ! dn/dh
          dndh(1)=0
          dndh(2)=0
          ! dB/dh
          dBdh(1)=0
          dBdh(2)=0
          ! dSf/dh
          dSfdh(1)=
     & Sf*(2/mn_avg*dndh(1)-5/3*B(1)/A_avg+2/3/B_avg*dBdh(1))
          dSfdh(2)=
     & Sf*(2/mn_avg*dndh(2)-5/3*B(2)/A_avg+2/3/B_avg*dBdh(2))
          ! gA(dh/dx+Sf)
          gAd_dh(1)=g*A_avg*(-1+dist*dSfdh(1))
          gAd_dh(2)=g*A_avg*(1+dist*dSfdh(2))
          gdAdh_(1)=0.5*g*B(1)*(pg(2)-pg(1)+Sf*dist)
          gdAdh_(2)=0.5*g*B(2)*(pg(2)-pg(1)+Sf*dist)
          
          dMdh(1)=xif*(dvQdh(1)+gAd_dh(1)+gdAdh_(1))
          dMdh(2)=xif*(dvQdh(2)+gAd_dh(2)+gdAdh_(2))
          
          ! dn/dQ
          dndQ(1)=0
          dndQ(2)=0
          ! dSf/dQ
          dSfdQ(1)=Sf*(2*dndQ(1)/mn_avg+1/Q_avg)
          dSfdQ(2)=Sf*(2*dndQ(2)/mn_avg+1/Q_avg)
          if(Q_avg==0) dSfdQ(:)=0                 !!!!! Need to check
          ! dQ/dt
          if(kstdy==0) then
              dQdt(1)=dist/2/dt
              dQdt(2)=dist/2/dt
          else
              dQdt(1)=0
              dQdt(2)=0
          endif
          ! dvQ/dx
          dvQdQ(1)=-2*Qg(1)/A(1)
          dvQdQ(2)=2*Qg(2)/A(2)
          ! gA(dh/dx+Sf)
          gAd_dQ(1)=g*A_avg*dist*dSfdQ(1)
          gAd_dQ(2)=g*A_avg*dist*dSfdQ(2)
          
          dMdQ(1)=dQdt(1)+xif*(dvQdQ(1)+gAd_dQ(1))
          dMdQ(2)=dQdt(2)+xif*(dvQdQ(2)+gAd_dQ(2))
          
          !!! Right hand side matrix !!!
          ! dQ/dx
          C=xif*(Qg(2)-Qg(1))+(1-xif)*(Q1(2)-Q1(1))
          ! dA/dt
          if(kstdy==0) then
              C=C+dist/2/dt*(A(1)+A(2)-A1(1)-A1(2))
          endif
          ! dvQ/dx
          M=xif*(Qg(2)**2/A(2)-Qg(1)**2/A(1))+
     & (1-xif)*(Q1(2)**2/A1(2)-Q1(1)**2/A1(1))
          ! gA(dh/dx+Sf)
          M=M+xif*g*A_avg*(pg(2)-pg(1)+dist*Sf)+
     & (1-xif)*g*A1_avg*(p1(2)-p1(1)+dist*Sf1)
          ! dQ/dt
          if(kstdy==0) then
              M=M+dist/2/dt*(Qg(2)+Qg(1)-Q1(2)-Q1(1))
          endif
          C=-C
          M=-M
          
!---------! Assemble the local matrix
          da(1,1)=dCdQ(1)
          da(1,2)=dCdh(1)
          da(1,3)=dCdQ(2)
          da(1,4)=dCdh(2)
          da(2,1)=dMdQ(1)
          da(2,2)=dMdh(1)
          da(2,3)=dMdQ(2)
          da(2,4)=dMdh(2)
          ra(1)=C             ! Right hand side a matrix
          ra(2)=M
          
!---------! Assemble the global matrix
          !j=nnode+2*i         ! Row number in A, B matrices
          !n=nnode+2*(i-1)     ! Column number in A matrix
          j=2*i
          n=2*(i-1)
          do k=1,4
              Gl(j,k)=Gl(j,k)+da(1,k)
              Gl(j+1,k)=Gl(j+1,k)+da(2,k)
          enddo
          Gr(j) = Gr(j) + ra(1)
          Gr(j+1) = Gr(j+1) + ra(2)
      enddo
      
!-----! Boundary Condition
      ! Upstream
      !j=nnode+1           ! Row number in A, B matrices
      n=river(1)          ! node number
      j=1
      if(kode(n)==0) then
          Gl(j,1)=1
          Gl(j,2)=0
          !!! Add time vary bc
          Gr(j)=0          ! flux BC
      elseif(kode(n)==1) then
          Gl(j,1)=0 
          Gl(j,2)=1
          !!! Add time vary bc
          Gr(j)=0          ! head BC
      endif
      
      ! Downstream
      !j=nnode+2*nriver    ! Row number in A, B matrices
      n=river(nriver)     ! node number
      j=2*nriver
      if(kode(n)==0) then
          Gl(j,1)=1
          Gl(j,2)=0
          !!! Add time vary bc
          Gr(j)=0          ! flux BC
      elseif(kode(n)==1) then
          Gl(j,1)=0 
          Gl(j,2)=1
          !!! Add time vary bc
          Gr(j)=0          ! head BC
      endif
      
      return
      endsubroutine
      
      subroutine ShallowWater11(Gl,Gr,its,mband,nnode,nnode_r,
     & p,p_curent,ppp,kstdy,dt,x,y,river,nriver,kode,
     & Q_river,Q1_river,QQQ_river)
      implicit none
      
      integer i,j,k,n
      
      integer its,nnode,Mband,kstdy,kode(nnode),nnode_r
      real*8 Gl(2*nnode_r,mband),Gr(2*nnode_r),
     & p(nnode_r),p_curent(nnode_r),ppp(nnode_r),dt,
     & x(nnode),y(nnode),z(nnode),
     & Q_river(nnode_r),Q1_river(nnode_r),QQQ_river(nnode_r)
      
      integer nriver,river(nriver)
      
      integer ng(2)
      real*8 dist,xif
      
      ! Manning/s equation
      real*8 pg(2),Qg(2),B(2),A(2),mn(2),Sf,R,
     & p1(2),Q1(2),B1(2),A1(2),Sf1,
     & mn0,B0,g,
     & A_avg,B_avg,mn_avg,Q_avg,
     & A1_avg
      
      real*8 dBdh(2),dCdh(2),dCdQ(2),dvQdh(2),dndh(2),
     & dSfdh(2),gAd_dh(2),gdAdh_(2),dMdh(2),dndQ(2),
     & dSfdQ(2),dQdt(2),dvQdQ(2),gAd_dQ(2),dMdQ(2)
      
      real*8 ra(2),da(2,4),C,M
      
      
      Xif=1!0.55 ! 0.55<Xif<0.6 is recommended for the stability and accuracy.
      !Xif=0.55
      
      !if(nriver==0) return
      if(its/=2) return ! Only Newton Raphson is implemented
      
      ! Saint Venant Equation
      ! 1-D shallow water equation
      ! 
      ! Finite Difference Preissmann Scheme
      ! How about use Abbott and Ionescu Scheme?
      ! Preissmann scheme has advantages over Abbott-Ionescu scheme 
      ! since it allows non-equidistant grids. 
      ! Both of them cannot deal with the transcritical flow well.
      do i=1,nriver-1
          
          mn0=0.015 ! Manning's roughness n
          B0=1 ! river width
          
          !!! Add unit check
          g=9.8 ! gravity m/s2
          do j=1,2
              ng(j)=river(i+j-1)  ! node number
              mn(j)=mn0
              
              ! Future time step
              !pg(j)=p(ng(j))      ! pressure head
              !Qg(j)=Q_river(ng(j)) ! Flow rate
              pg(j)=p(i)      ! pressure head
              Qg(j)=Q_river(i) ! Flow rate
              !Hg(j)=p(ng(j))+z(ng(j)) ! Total head
              B(j)=B0
              A(j)=pg(j)*B(j)
              
              ! Current time step
              !p1(j)=p_curent(ng(j))
              !Q1(j)=Q1_river(ng(j))
              p1(j)=p_curent(i)
              Q1(j)=Q1_river(i) ! Flow rate
              B1(j)=B0
              A1(j)=p1(j)*B1(j)
          enddo
          
          ! Length
    !     dist=sqrt((x(ng(2))-x(ng(1)))**2+
    ! & ((y(ng(2))-y(ng(1)))**2+((z(ng(2))-z(ng(1)))**2)))
          dist=sqrt((x(ng(2))-x(ng(1)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(1)))**2)
          
!---------! Friction slope by Manning's eq.
          mn_avg=(mn(1)+mn(2))/2
          
          A1_avg=(A1(1)+A1(2))/2 ! Avg cross section area
          B_avg=(B1(1)+B1(2))/2
          R=A1_avg/B_avg
          Q_avg=(Q1(1)+Q1(2))/2
          Sf1=mn_avg**2*abs(Q_avg)*Q_avg/A1_avg**2/R**(4/3)
          
          A_avg=(A(1)+A(2))/2 ! Avg cross section area
          B_avg=(B(1)+B(2))/2
          R=A_avg/B_avg
          Q_avg=(Qg(1)+Qg(2))/2
          Sf=mn_avg**2*abs(Q_avg)*Q_avg/A_avg**2/R**(4/3)
          
!---------! Newton Raphson
          !!! Left hand side matrix !!!
          ! Compute d(.)/dh and d(.)/dQ
          ! C: Continuity equation
          ! dA/dt
          if(kstdy==0) then
              dCdh(1)=dist/2/dt*B(1)
              dCdh(2)=dist/2/dt*B(2)
          else
              dCdh(1)=0
              dCdh(2)=0
          endif
          
          ! dQ/dx
          dCdQ(1)=-xif
          dCdQ(2)=xif
          
          ! M: Momentum equation
          ! dvQ/dx
          dvQdh(1)=Qg(1)**2*B(1)/A(1)**2
          dvQdh(2)=-Qg(2)**2*B(2)/A(2)**2
          
          ! dn/dh
          dndh(1)=0
          dndh(2)=0
          ! dB/dh
          dBdh(1)=0
          dBdh(2)=0
          ! dSf/dh
          dSfdh(1)=
     & Sf*(2/mn_avg*dndh(1)-5/3*B(1)/A_avg+2/3/B_avg*dBdh(1))
          dSfdh(2)=
     & Sf*(2/mn_avg*dndh(2)-5/3*B(2)/A_avg+2/3/B_avg*dBdh(2))
          ! gA(dh/dx+Sf)
          gAd_dh(1)=g*A_avg*(-1+dist*dSfdh(1))
          gAd_dh(2)=g*A_avg*(1+dist*dSfdh(2))
          gdAdh_(1)=0.5*g*B(1)*(pg(2)-pg(1)+Sf*dist)
          gdAdh_(2)=0.5*g*B(2)*(pg(2)-pg(1)+Sf*dist)
          
          dMdh(1)=xif*(dvQdh(1)+gAd_dh(1)+gdAdh_(1))
          dMdh(2)=xif*(dvQdh(2)+gAd_dh(2)+gdAdh_(2))
          
          ! dn/dQ
          dndQ(1)=0
          dndQ(2)=0
          ! dSf/dQ
          dSfdQ(1)=Sf*(2*dndQ(1)/mn_avg+1/Q_avg)
          dSfdQ(2)=Sf*(2*dndQ(2)/mn_avg+1/Q_avg)
          if(Q_avg==0) dSfdQ(:)=0                 !!!!! Need to check
          ! dQ/dt
          if(kstdy==0) then
              dQdt(1)=dist/2/dt
              dQdt(2)=dist/2/dt
          else
              dQdt(1)=0
              dQdt(2)=0
          endif
          ! dvQ/dx
          dvQdQ(1)=-2*Qg(1)/A(1)
          dvQdQ(2)=2*Qg(2)/A(2)
          ! gA(dh/dx+Sf)
          gAd_dQ(1)=g*A_avg*dist*dSfdQ(1)
          gAd_dQ(2)=g*A_avg*dist*dSfdQ(2)
          
          dMdQ(1)=dQdt(1)+xif*(dvQdQ(1)+gAd_dQ(1))
          dMdQ(2)=dQdt(2)+xif*(dvQdQ(2)+gAd_dQ(2))
          
          !!! Right hand side matrix !!!
          ! dQ/dx
          C=xif*(Qg(2)-Qg(1))+(1-xif)*(Q1(2)-Q1(1))
          ! dA/dt
          if(kstdy==0) then
              C=C+dist/2/dt*(A(1)+A(2)-A1(1)-A1(2))
          endif
          ! dvQ/dx
          M=xif*(Qg(2)**2/A(2)-Qg(1)**2/A(1))+
     & (1-xif)*(Q1(2)**2/A1(2)-Q1(1)**2/A1(1))
          ! gA(dh/dx+Sf)
          M=M+xif*g*A_avg*(pg(2)-pg(1)+dist*Sf)+
     & (1-xif)*g*A1_avg*(p1(2)-p1(1)+dist*Sf1)
          ! dQ/dt
          if(kstdy==0) then
              M=M+dist/2/dt*(Qg(2)+Qg(1)-Q1(2)-Q1(1))
          endif
          C=-C
          M=-M
          
!---------! Assemble the local matrix
          da(1,1)=dCdQ(1)
          da(1,2)=dCdh(1)
          da(1,3)=dCdQ(2)
          da(1,4)=dCdh(2)
          da(2,1)=dMdQ(1)
          da(2,2)=dMdh(1)
          da(2,3)=dMdQ(2)
          da(2,4)=dMdh(2)
          ra(1)=C             ! Right hand side a matrix
          ra(2)=M
          
!---------! Assemble the global matrix
          !j=nnode+2*i         ! Row number in A, B matrices
          !n=nnode+2*(i-1)     ! Column number in A matrix
          j=2*i
          n=2*(i-1)
          do k=1,4
              Gl(j,k)=Gl(j,k)+da(1,k)
              Gl(j+1,k)=Gl(j+1,k)+da(2,k)
          enddo
          Gr(j) = Gr(j) + ra(1)
          Gr(j+1) = Gr(j+1) + ra(2)
      enddo
      
      
      !Gl(:,:)=0
      !Gl(1,1)=1
      !do i=2,nnode_r
      !    j=2*(i-1)
      !    Gl(j,2)=1
      !    Gl(j+1,3)=1
      !enddo
      !Gl(2*nnode_r,2)=1
      
      
!-----! Boundary Condition
      ! Upstream
      !j=nnode+1           ! Row number in A, B matrices
      n=river(1)          ! node number
      j=1
      if(kode(n)==0) then
          Gl(j,1)=1
          Gl(j,2)=0
          !!! Add time vary bc
          Gr(j)=0          ! flux BC
      elseif(kode(n)==1) then
          Gl(j,1)=0 
          Gl(j,2)=1
          !!! Add time vary bc
          Gr(j)=0          ! head BC
      endif
      
      ! Downstream
      !j=nnode+2*nriver    ! Row number in A, B matrices
      n=river(nriver)     ! node number
      j=2*nriver
      if(kode(n)==0) then
          Gl(j,1)=1
          Gl(j,2)=0
          !!! Add time vary bc
          Gr(j)=0          ! flux BC
      elseif(kode(n)==1) then
          Gl(j,1)=0 
          Gl(j,2)=1
          !!! Add time vary bc
          Gr(j)=0          ! head BC
      endif
      
      return
      endsubroutine
      
      subroutine ShallowWater2(Gl,Gr,Nc,Nt,mband,nnode,its,
     & p,p_curent,ppp,kstdy,dt,x,y,z,kode,ModDims23,
     & river,nriver,p_ic0,S0,C0,
     & adj,Q)
      implicit none
      
      integer i,j,k,m,n,nn
      
      integer Nc(nnode,mband),Nt(nnode),its,nnode,Mband,
     & kstdy,kode(nnode)
      real*8 Gl(nnode,mband),Gr(nnode),
     & p(nnode),p_curent(nnode),ppp(nnode),dt,
     & x(nnode),y(nnode),z(nnode),Q(nnode)
      
      integer nriver,river(nriver)
      
      integer ng(3)
      real*8 pg(3),p1(3)
      real*8 dist1,dist2,dist(2),xif,Courant
      
      ! Chezy's equation
      real*8 C0(nriver),C(2),S0(nriver),S(2),p_ic0(nriver),p_ic(2)
      
      real*8 ra,da(1,3),f,dfdh(3),
     & A1,A2,D,u
      
      ! Adjoint
      integer adj
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! Add steady state?
      ! xif /= 1 has bug, for both Picard and Newton Raphson. Not sure why.
      ! 
      ! Probably it is because xif in simulation.dat is 1. 2022.02.17 yuli. Need to check.
      Xif=1.0
      
      ! Linearized Diffusion wave equation
      ! 
      ! Diffusion: Central Space 
      ! Advection: Backward Spacing
      ! Time:      Forward Time Finite Difference Scheme
      do i=2,nriver-1
          
          ! C can be
          ! C0=R**(1/6)/n
          ! n is manning, R is hydraulic radius.
          
          !C0=58 ! Chezy's coef m^0.5/s
          !C0=C0*3600
          !S0=0.0001 ! river bed slope
          !p_ic=2 ! initial water depth
          !!! Need to assume constant values for C0, S0, and p_ic when deriving the linearized diffusion wave equation.
          do j=1,2
              k=i+j-2
              m=i+j-1
              
              C(j)=(C0(k)+C0(m))/2
              S(j)=(S0(k)+S0(m))/2
              p_ic(j)=(p_ic0(k)+p_ic0(m))/2
          enddo
          
          do j=1,3
              ng(j)=river(i+j-2)  ! node number
              
              ! Future time step
              pg(j)=p(ng(j))      ! pressure head
              !Hg(j)=p(ng(j))+z(ng(j)) ! Total head
              
              ! Current time step
              p1(j)=p_curent(ng(j))
          enddo
          
          ! Length
          if(ModDims23==2) then
              dist(1)=sqrt((x(ng(2))-x(ng(1)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(1)))**2)
              dist(2)=sqrt((x(ng(2))-x(ng(3)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(3)))**2)
          else
              dist(1)=sqrt((x(ng(2))-x(ng(1)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(1)))**2+(z(ng(2))-z(ng(1)))**2)
              dist(2)=sqrt((x(ng(2))-x(ng(3)))**2+   ! Upstream is zero and downstream is positive distance.
     & (y(ng(2))-y(ng(3)))**2+(z(ng(2))-z(ng(3)))**2)
          endif
          
          ! Central Advection
          ! u=1.5*C*sqrt(S*p_ic)   ! w, advection velocity
          !dist1=dist(1)+dist(2)
          ! Harmonic mean
          !u=1/(1.5*C(1)*sqrt(S(1)*p_ic(1)))
          !u=u+1/(1.5*C(2)*sqrt(S(2)*p_ic(2)))
          !u=2/u   ! w, advection velocity
          ! Backward Advection
          dist1=dist(1)
          u=1.5*C(1)*sqrt(S(1)*p_ic(1))   ! w, advection velocity
          Courant=u*dt/dist(1)
          
          ! Diffusion, d2h/dx2
          D=u*p_ic(1)/3/S(1)          ! mu, diffusion coefficient
          dist2=dist(1)**2+dist(2)**2
          ! Harmonic mean
          !D=1/(1.5*C(1)*sqrt(S(1)*p_ic(1))*p_ic(1)/3/S(1))
          !D=D+1/(1.5*C(2)*sqrt(S(2)*p_ic(2))*p_ic(2)/3/S(2))
          !D=2/D          ! mu, diffusion coefficient
              
          if(its==1) then
!---------! Picard
              !!! Left hand side matrix !!!
              ! Backward Advection
              dfdh(1)=xif*(-u/dist(1)-D*2/dist2)
              dfdh(2)=1/dt+xif*(u/dist(1)+D*4/dist2)
              dfdh(3)=-xif*D*2/dist2
          
              !!! Right hand side matrix !!!
              f=p1(2)/dt+
     & (1-xif)*(u*(p1(2)-p1(1))/dist(1)+2*D*(p1(1)-2*p1(2)+p1(3))/dist2)
              
          elseif(its==2) then
!---------! Newton Raphson
              ! f'(h)*dh=-f(h)
              ! f(h)=governing equation
              ! 
              !!! Left hand side matrix !!!
              ! Compute d(.)/dh
              
              ! Advection, dh/dx
              ! Central Advection
        !      A1=xif*((pg(3)-pg(1))/dist1)+
        ! & (1-xif)*((p1(3)-p1(1))/dist1)
              ! Backward Advection
              A1=xif*((pg(2)-pg(1))/dist1)+
     & (1-xif)*((p1(2)-p1(1))/dist1)
          
              ! Diffusion, d2h/dx2
              A2=2*xif*((pg(3)-2*pg(2)+pg(1))/dist2)+
     & 2*(1-xif)*((p1(3)-2*p1(2)+p1(1))/dist2)
          
              ! Central Advection
              !dfdh(1)=-u*xif/dist1-D*2*xif/dist2
              !dfdh(2)=1/dt+D*4*xif/dist2
              !dfdh(3)=u*xif/dist1-D*2*xif/dist2
              ! Backward Advection
              dfdh(1)=-u*xif/dist1-D*2*xif/dist2
              dfdh(2)=1/dt+u*xif/dist1+D*4*xif/dist2
              dfdh(3)=-D*2*xif/dist2
          
              !!! Right hand side matrix !!!
              f=(pg(2)-p1(2))/dt+u*A1-D*A2
              f=-f
          endif
          
!---------! Assemble the local matrix
          da(1,1)=dfdh(1)
          da(1,2)=dfdh(2)
          da(1,3)=dfdh(3)
          ra=f             ! Right hand side a matrix
          
          ! 2-D
          if(ModDims23==2) then
              ! rectangle
              da(:,:)=da(:,:)*144
              ra=ra*144
              ! triangle
              !da(:,:)=da(:,:)*180
              !ra=ra*180
          endif
          
!---------! Assemble the global matrix
          !j=nnode+i         ! Row number in A, B matrices
          !n=nnode+i         ! Column number in A matrix
          !j=i
          j=ng(2)         ! Row number in A, B matrices
          do k=1,3
              n=ng(k)     ! Column number in the full A matrix
              nn=Nt(j)
              !nn=mband
              do m=1,nn
                  if(n==Nc(j,m)) then
                      Gl(j,m)=Gl(j,m)+da(1,k)
                      exit
                  endif
              enddo
          enddo
          Gr(j) = Gr(j) + ra
      enddo
      
!-----! Boundary Condition
      do i=1,2
          if(i==1) n=river(1)         ! Upstream node number
          if(i==2) n=river(nriver)    ! Downstream node number
          
          ! Flux (velocity) BC
          if(i==1 .and. kode(n)==0) then
              ! Chezy's equation
              ! Assume channel width >> water depth.
              ! Assume friction slope = bed slope.
              if(i==1) p(n)=(Q(n)/C0(1))**2/S0(1)
              if(i==2) p(n)=(Q(n)/C0(nriver))**2/S0(nriver)
          endif
          
          Gl(n,:)=0
          nn=Nt(n)
          do m=1,nn
              if(n==Nc(n,m)) then
                  Gl(n,m)=1
                  exit
              endif
          enddo
          if(adj==0) then
              if(its==1) Gr(n)=p(n)       ! head BC
              if(its==2) Gr(n)=0          ! head BC
          else
              Gr(n)=0       ! head BC
          endif
      enddo
      
      return
      endsubroutine
      
      subroutine ShallowWater2_u(nnode,q1,q2,q3,x,y,z,ModDims23,
     & river,nriver,p_ic0,S0,C0,Q)
      implicit none
      
      integer i,j,k,m,n,nn
      
      integer nnode
      real*8 q1(nnode),q2(nnode),q3(nnode),
     & x(nnode),y(nnode),z(nnode),Q(nnode)
      
      integer nriver,river(nriver)
      real*8 tmpx,tmpy
      
      ! Chezy's equation
      real*8 C0(nriver),C(2),S0(nriver),S(2),p_ic0(nriver),p_ic(2)
      
      real*8 u
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! Linearized Diffusion wave equation
      ! 
      ! Diffusion: Central Space 
      ! Advection: Backward Spacing
      ! Time:      Forward Time Finite Difference Scheme
      do i=2,nriver-1
          
          ! C can be
          ! C0=R**(1/6)/n
          ! n is manning, R is hydraulic radius.
          
          !C0=58 ! Chezy's coef m^0.5/s
          !C0=C0*3600
          !S0=0.0001 ! river bed slope
          !p_ic=2 ! initial water depth
          !!! Need to assume constant values for C0, S0, and p_ic when deriving the linearized diffusion wave equation.
          do j=1,2
              k=i+j-2
              m=i+j-1
              
              C(j)=(C0(k)+C0(m))/2
              S(j)=(S0(k)+S0(m))/2
              p_ic(j)=(p_ic0(k)+p_ic0(m))/2
          enddo
          
          ! Central Advection
          ! u=1.5*C*sqrt(S*p_ic)   ! w, advection velocity
          !dist1=dist(1)+dist(2)
          ! Harmonic mean
          !u=1/(1.5*C(1)*sqrt(S(1)*p_ic(1)))
          !u=u+1/(1.5*C(2)*sqrt(S(2)*p_ic(2)))
          !u=2/u   ! w, advection velocity
          ! Backward Advection
          u=1.5*C(1)*sqrt(S(1)*p_ic(1))   ! w, advection velocity
          !Courant=u*dt/dist(1)
      !enddo
      
      !    do i=2,nriver
              n=river(i-1)
              m=river(i)
              
              tmpx=x(m)-x(n)
              tmpy=y(m)-y(n)
              
              tmpx=tmpx*sqrt(u**2/(tmpx**2+tmpy**2))
              tmpy=tmpy*sqrt(u**2/(tmpx**2+tmpy**2))
              q1(m)=q1(m)+tmpx
              !q1(m)=0
              q2(m)=q2(m)+tmpy
              !q2(m)=1! 0.7
          enddo
          
      return
      endsubroutine
      
      SUBROUTINE CONECT_river(Locate,MBAND,Nconct,Ndiag,nelem,nnode,
     & Ntotal)
      IMPLICIT NONE

      INTEGER nelem,nnode,MBAND
      INTEGER i,j,k,m,n
      !REAL*8 
      INTEGER Locate(2*nnode),Nconct(2*nnode,MBAND),Ndiag(2*nnode),
     & Ntotal(2*nnode)
      
      Nconct(:,:)=0
      Locate(:) = 0
      
      !DO i=1,nnode
      !  Ntotal(i)=1
      !  Nconct(i,1)=i
      !ENDDO
      
      ! Useless for orthomin?
      ! Number of element around a node
      Locate(1)=1
      DO i=2,nnode
          j=2*(i-1)
          Locate(j)=2
          Locate(j+1)=2
      ENDDO
      Locate(2*nnode)=1
      
      ! Node numbers surround a node
      ! None zero column in A matrix
      Nconct(1,1)=1
      Nconct(1,2)=2
      do i=2,nnode
          j=2*(i-1)
          Nconct(j,1)=j-1
          Nconct(j,2)=j
          Nconct(j,3)=j+1
          Nconct(j,4)=j+2
          Nconct(j+1,1)=j-1
          Nconct(j+1,2)=j
          Nconct(j+1,3)=j+1
          Nconct(j+1,4)=j+2
      enddo
      Nconct(2*nnode,1)=2*nnode-1
      Nconct(2*nnode,2)=2*nnode
      
      ! Column number in Nconct is diagonal term in A matrix
      Ndiag(1)=1
      do i=2,nnode
          j=2*(i-1)
          Ndiag(j)=2
          Ndiag(j+1)=3
      enddo
      Ndiag(2*nnode)=2
      
      ! Number of none zero value in Nconct
      Ntotal(1)=2
      do i=2,nnode
          j=2*(i-1)
          Ntotal(j)=4
          Ntotal(j+1)=4
      enddo
      Ntotal(2*nnode)=2
      
      return
      ENDSUBROUTINE