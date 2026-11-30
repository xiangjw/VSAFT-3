C**********************************************************************
C---- Subroutine for moving the particles back along the characteristics
C**********************************************************************
      SUBROUTINE MOVE(Ak3,Cp,Cpn,Dt,Kd,Ne,Nn,Node,Nodm,Q1,Q2,T,X,Y)
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - AK3
!A INPUT  - CP
!A OUTPUT - CPN
!A INPUT  - DT
!A INPUT  - KD
!A INPUT  - NE
!A INPUT  - NN
!A PASSED - NODE
!A INPUT  - NODM
!A INPUT  - Q1
!A INPUT  - Q2
!A INPUT  - T
!A INPUT  - X
!A INPUT  - Y
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       SHAPE
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  DX1      DX2      DX3      DX4      DY1      DY2
!             DY3      DY4      I        J        NEP      NJ
!             NUS      R        SF       V1       V2       X1       X2
!             X3       X4       Y1       Y2       Y3       Y4
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG


      REAL*8 Ak3 , Cp , Cpn , Dt , dx1 , dx2 , dx3 , dx4 , dy1 , dy2 ,
     &     dy3 , dy4 , Q1 , Q2 , r , sf , T , v1 , v2 , X
      REAL*8 x1 , x2 , x3 , x4 , Y , y1 , y2 , y3 , y4
      INTEGER i , j , Kd , Ne , nep , nj , Nn , Node , Nodm , nus
C*** End of declarations inserted by SPAG
      DIMENSION Cp(Nn) , Cpn(Nn) , Kd(Nn) , Node(Nn,32) , Nodm(Ne,5) ,
     &          Q1(Nn) , Q2(Nn) , sf(4) , T(Nn) , X(Nn) , Y(Nn)
 
      r = 1./(1. + Ak3)
      DO i = 1 , Nn
        IF ( Kd(i)==1 ) THEN
          Cpn(i) = Cp(i)
          GOTO 100
        ENDIF
        v1 = Q1(i)/T(i)*r
        v2 = Q2(i)/T(i)*r
        x1 = X(i) - .5*v1*Dt
        y1 = Y(i) - .5*v2*Dt
        CALL SHAPE(i,Kd,Ne,Nn,x1,y1,X,Y,Node,Nodm,nep,sf)
        dx1 = 2.*(X(i) - x1)
        dy1 = 2.*(Y(i) - y1)
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        x2 = X(i) - .5*v1*Dt
        y2 = Y(i) - .5*v2*Dt
        CALL SHAPE(i,Kd,Ne,Nn,x2,y2,X,Y,Node,Nodm,nep,sf)
        dx2 = 2.*(X(i) - x2)
        dy2 = 2.*(Y(i) - y2)
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        x3 = X(i) - v1*Dt
        y3 = Y(i) - v2*Dt
        CALL SHAPE(i,Kd,Ne,Nn,x3,y3,X,Y,Node,Nodm,nep,sf)
        dx3 = X(i) - x3
        dy3 = Y(i) - y3
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        dx4 = v1*Dt
        dy4 = v2*Dt
        x4 = X(i) - (dx1 + 2.*(dx2 + dx3) + dx4)/6.
        y4 = Y(i) - (dy1 + 2.*(dy2 + dy3) + dy4)/6.
        CALL SHAPE(i,Kd,Ne,Nn,x4,y4,X,Y,Node,Nodm,nep,sf)
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        Cpn(i) = 0.
        DO j = 1 , nus
          Cpn(i) = Cpn(i) + sf(j)*Cp(Nodm(nep,j))
        ENDDO
 100  ENDDO
      END SUBROUTINE MOVE
C**********************************************************************
C---- Subroutine for moving the particles back along the characteristics
C**********************************************************************
      SUBROUTINE MOVE2(Ak3,Cp,Cpn,Dt,Kd,Ne,Nn,
     & Locate,Node,Nodm,Q1,Q2,T,X,Y,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue)
      IMPLICIT NONE

      REAL*8 Ak3 , Cp , Cpn , Dt , dx1 , dx2 , dx3 , dx4 , dy1 , dy2 ,
     &     dy3 , dy4 , Q1 , Q2 , r , sf , T , v1 , v2 , X
      REAL*8 x1 , x2 , x3 , x4 , Y , y1 , y2 , y3 , y4
      INTEGER i,j,Kd,Ne,nep,nj,Nn,Node,Nodm,nus,locate(Nn)
C*** End of declarations inserted by SPAG
      DIMENSION Cp(Nn) , Cpn(Nn) , Kd(Nn) , Node(Nn,32) , Nodm(Ne,5) ,
     &          Q1(Nn) , Q2(Nn) , sf(4) , T(Nn) , X(Nn) , Y(Nn)
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Ne,3) ! Link MatCenter to element number
      real*8 maxx,minx,maxy,miny
 
      ! Yu-Li modified. 2020.04.22
      
      minx=minval(x(:))
      maxx=maxval(x(:))
      miny=minval(y(:))
      maxy=maxval(y(:))
      
      r = 1./(1. + Ak3)
      DO i = 1 , Nn
        IF ( Kd(i)==1 ) THEN
          Cpn(i) = Cp(i)
          GOTO 100
        ENDIF
        
        ! eq see: A Numerical Model for Water Flow and Chemical Transport in Variably Saturated Porous Media
        ! Fourth-order Runge-Kutta
        ! Assume time is fixed on the previous time step.
        v1 = Q1(i)/T(i)*r          ! eq. 17
        v2 = Q2(i)/T(i)*r
        x1 = X(i) - .5*v1*Dt
        y1 = Y(i) - .5*v2*Dt
        !call find_elem(x1,y1,x,y,Nn,Ne,Nodm,node,locate,v2,i,nep)
        call find_elem2(x1,y1,x,y,Nn,Ne,Nodm,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny)
        CALL SHAPE2(i,Kd,Ne,Nn,x1,y1,X,Y,Node,Nodm,nep,sf)
        dx1 = 2.*(X(i) - x1)
        dy1 = 2.*(Y(i) - y1)
        
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        x2 = X(i) - .5*v1*Dt
        y2 = Y(i) - .5*v2*Dt
        !call find_elem(x2,y2,x,y,Nn,Ne,Nodm,node,locate,v2,i,nep)
        call find_elem2(x2,y2,x,y,Nn,Ne,Nodm,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny)
        CALL SHAPE2(i,Kd,Ne,Nn,x2,y2,X,Y,Node,Nodm,nep,sf)
        dx2 = 2.*(X(i) - x2)
        dy2 = 2.*(Y(i) - y2)
        
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        x3 = X(i) - v1*Dt
        y3 = Y(i) - v2*Dt
        !call find_elem(x3,y3,x,y,Nn,Ne,Nodm,node,locate,v2,i,nep)
        call find_elem2(x3,y3,x,y,Nn,Ne,Nodm,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny)
        CALL SHAPE2(i,Kd,Ne,Nn,x3,y3,X,Y,Node,Nodm,nep,sf)
        dx3 = X(i) - x3
        dy3 = Y(i) - y3
        
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        v1 = 0.
        v2 = 0.
        DO j = 1 , nus
          nj = Nodm(nep,j)
          v1 = v1 + sf(j)*Q1(nj)/T(nj)*r
          v2 = v2 + sf(j)*Q2(nj)/T(nj)*r
        ENDDO
        dx4 = v1*Dt
        dy4 = v2*Dt
        
        x4 = X(i) - (dx1 + 2.*(dx2 + dx3) + dx4)/6.   ! eq. 18e
        y4 = Y(i) - (dy1 + 2.*(dy2 + dy3) + dy4)/6.
        
        !call find_elem(x4,y4,x,y,Nn,Ne,Nodm,node,locate,v2,i,nep)
        call find_elem2(x4,y4,x,y,Nn,Ne,Nodm,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny)
        CALL SHAPE2(i,Kd,Ne,Nn,x4,y4,X,Y,Node,Nodm,nep,sf)
        nus = 4
        IF ( Nodm(nep,3)==Nodm(nep,4) .OR. Nodm(nep,4)==0 ) nus = 3
        !if(i==211 .or. i==114) then
        !    continue
        !endif
        !if(i==212 .or. i==115) then
        !    continue
        !endif
        Cpn(i) = 0.
        DO j = 1 , nus
          Cpn(i) = Cpn(i) + sf(j)*Cp(Nodm(nep,j))
        ENDDO
        
 100  ENDDO
      END SUBROUTINE
C***********************************************************************
C-- This subroutine computes the concentration by solving the transport
C   equation. The values of velocities and moisture content are taken as
C-- the average over the element.
C***********************************************************************
 
      subroutine CONCNT(Ac,Bc,Conc,Concp,Cpn,Cs,Dec,Dt,Eps,Kfltyp,Kodec,
     &                  Kprob,Loc,Mband,Nc,Nd,Nelem,Nnode,Nodmat,Nt,Pvc,
     &         Qvc,Q1,Q2,Rvc,Solflx,Svc,T,X,Xi,Xvc,Y,Iflag,printmessage,
     * AdjFlag,lochdata,LA,samptime)
      USE material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      REAL*8  area2, 
     &     bi , c1 , c2 , ca , ca1 , ca2 , cb , ci , Conc ,
     &     Concp , Cpn
      REAL*8 Cs , d11 , d12 , d22 , dln ,  Dt , ea ,
     &     ea1 , ea2 , eb , eb1 , Eps , fac1 , fac2 , fac3 , fac4 
      REAL*8 Q1 , Q2 , Solflx , T , v , v1 , v2 , 
     &     w1 , w2 ,  X , Xi , xmul , Y
      INTEGER i ,  Iflag , in , its , j , k , Kfltyp , Kodec ,
     &        Kprob , Loc , m , Mband , n , n1 , n2 , na , nb , Nc , Nd
      INTEGER Nelem , ng , Nnode , Nodmat , NSL , Nt , nus
C*** End of declarations inserted by SPAG
      
      
      REAL*8 Ac , Bc , Dec , Pvc , Qvc , Rvc , Svc , Xvc
 
      DIMENSION Ac(Nnode,Mband) , Bc(Nnode) , Conc(Nnode) , Concp(Nnode)
     &          , Cpn(Nnode) , Cs(Nnode) , Dec(Nnode,Mband) ,
     &          Kodec(Nnode) , Loc(Nnode) , Nc(Nnode,Mband) , Nd(Nnode)
     &          , Nodmat(Nelem,9) , Nt(Nnode) , Pvc(Nnode) , Qvc(Nnode)
     &          , Q1(Nnode) , Q2(Nnode) , Rvc(Nnode) , Solflx(Nnode) ,
     &          Svc(Nnode) , T(Nelem) , X(Nnode) , Xvc(Nnode) , Y(Nnode)
      DIMENSION bi(3) , ci(3) , ea(4,4) , ea1(4,4) , ea2(4,4) , eb(4) ,
     &          eb1(4,4) , ng(4)
 !	Modified By Jianwei Xiang, Define small number as 0
	REAL(8), PARAMETER :: dalta = 1.d-10
      
      integer AdjFlag,lochdata,LA,samptime
      real*8 pi2
      
      
      ! Axisymmetrical flow
      pi2 = 2.*3.14159
      
      DO i = 1 , Nnode
        Bc(i) = 0.
        DO j = 1 , Mband
          Ac(i,j) = 0.
        ENDDO
      ENDDO
 
C--   compute the constant factors to be used later
 
      !IF ( Kprob>=3 .and. Kprob<4 ) THEN !??? Why not IF ( Kprob>=3 .and. Kprob<=4 ) THEN ??? yu-li
      IF ( Kprob>=3 .and. Kprob<=4 ) THEN ! In 3D version, the code is IF ( Kprob>=3 .and. Kprob<=4 ) THEN ! fixed by yu-li 2016.02.08
C--     Transient solute transport problems
        fac4 = 1./(1. + 0.5*AK2*Dt)
        fac2 = (1. + AK3)/Dt
        fac3 = fac4*(AK1 + VLAMDA + 0.5*VLAMDA*AK2*Dt)
        fac1 = Xi*fac3 + fac2
       ! fac3 = (1. - Xi)*fac3    !JSC quote this line 
        fac4 = fac4*AK2
      ENDIF
 
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
C--     determine if this is a triangular or rectangular element
        nus = 4
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3
C--     initialize  EB(I)   array -- BC element matrix
C--     EA(I,J) array -- AC element matrix.
        DO i = 1 , nus
C--       NG is the global node number
          ng(i) = Nodmat(n,i)
          eb(i) = 0.
          DO j = 1 , nus
            ea1(i,j) = 0.
            ea2(i,j) = 0.
            eb1(i,j) = 0.
            ea(i,j) = 0.
          ENDDO
        ENDDO
c
C--     Compute the centroidal values of disperion coefficients
C       and velocity
C
        v1 = 0.
        v2 = 0.
        DO i = 1 , nus
          v1 = v1 + Q1(ng(i))/nus
          v2 = v2 + Q2(ng(i))/nus
        ENDDO
        v = SQRT(v1*v1 + v2*v2)
	    if(dabs(V)<dalta) then    !JSC
            v=1.          !JSC
            c1=0.             !JSC
            c2=0.        !JSC
       else             !JSC
        c1 = v1*v1/v
        c2 = v2*v2/v
       endif           !JSC
        d11 = DLONG(m)*c1 + DTR(m)*c2 + DMOL(m)
        d12 = (DLONG(m) - DTR(m))*v1*v2/v
        d22 = DLONG(m)*c2 + DTR(m)*c1 + DMOL(m)
 
C--     compute element matrices for triangular element using centroid
 
C       value
        IF ( nus==3 ) THEN
          bi(1) = Y(ng(2)) - Y(ng(3))
          bi(2) = Y(ng(3)) - Y(ng(1))
          bi(3) = Y(ng(1)) - Y(ng(2))
          ci(1) = X(ng(3)) - X(ng(2))
          ci(2) = X(ng(1)) - X(ng(3))
          ci(3) = X(ng(2)) - X(ng(1))
          xmul = 1.
C--       KFLTYP = 1 axysymmetrical flow
          !IF ( Kfltyp==1 ) xmul = (X(ng(1)) + X(ng(2)) + X(ng(3)))/3. ! Fixed by yuli 2025.10.29
          IF(Kfltyp==1) xmul = (X(ng(1)) + X(ng(2)) + X(ng(3)))/3.*pi2 ! Fixed by yuli 2025.10.29
          area2 = ci(3)*bi(2) - ci(2)*bi(3)
C--       formulate the coefficient element matrix A (multiply by 24)
          ca1 = 12.*xmul/area2
          ca2 = 4.*xmul
          IF ( Iflag==1 ) THEN
C           iflag =1, Modified Methods of Characteristics is used
            DO i = 1 , 3
              DO j = 1 , 3
                ea(i,j) = ca1*(d11*bi(i)*bi(j) + d12*(bi(i)*ci(j) + bi(j
     &                    )*ci(i)) + d22*ci(i)*ci(j))
              ENDDO
            ENDDO
          ELSE
C--         iflag=0, finite element scheme is used
            DO i = 1 , 3
              DO j = 1 , 3
                ea(i,j) = ca1*(d11*bi(i)*bi(j) + d12*(bi(i)*ci(j) + bi(j
     &                    )*ci(i)) + d22*ci(i)*ci(j))
     &                    + ca2*(v1*bi(j) + v2*ci(j))
              ENDDO
            ENDDO
          ENDIF
C--       formulate the Flux vector
          DO i = 1 , 3
            na = i
            nb = i + 1
            IF ( nb==4 ) nb = 1
            n1 = ng(na)
            n2 = ng(nb)
!modified by jianwei xiang, !=0 changed to >delta
      IF((abs(Solflx(n1)) > dalta) .AND. (abs(Solflx(n2)) > dalta)) THEN
              dln = xmul*SQRT((X(n1) - X(n2))**2 + (Y(n1) - Y(n2))**2)
              eb(na) = 4.*(2.0*Solflx(n1) + Solflx(n2))*dln
              eb(nb) = 4.*(Solflx(n1) + 2.0*Solflx(n2))*dln
            ENDIF
          ENDDO
C--       formulate the Bij matrix (Lumped formulation)
          cb = xmul*area2*4.
          DO i = 1 , 3
            eb1(i,i) = cb
          ENDDO
 
        ELSE
C--       compute element matrices for rectangular element (centroid
C--       values) (multiply by 72)
          w1 = X(ng(2)) - X(ng(1))
          w2 = Y(ng(3)) - Y(ng(2))
          xmul = 1.
C--       KFLTYP = 1 axisymmetrical flow
          !IF ( Kfltyp==1 ) xmul = .5*(X(ng(1)) + X(ng(2)))    ! Fixed by yuli 2025.10.29
          IF ( Kfltyp==1 ) xmul = .5*(X(ng(1)) + X(ng(2)))*pi2 ! Fixed by yuli 2025.10.29
C--       formulate the coefficient matrix A at the element level
          ca = 12.*xmul*d11*w2/w1
          ea(1,1) = 2.*ca
          ea(1,2) = -ea(1,1)
          ea(1,3) = -ca
          ea(1,4) = ca
          ea(2,2) = ea(1,1)
          ea(2,3) = ca
          ea(2,4) = ea(1,3)
          ea(3,3) = ea(1,1)
          ea(3,4) = ea(1,2)
          ea(4,4) = ea(1,1)
          ca1 = 36.*xmul*d12
          ea1(1,1) = ca1
          ea1(1,2) = 0.
          ea1(1,3) = -ca1
          ea1(1,4) = 0.
          ea1(2,2) = -ca1
          ea1(2,3) = 0.
          ea1(2,4) = ca1
          ea1(3,3) = ca1
          ea1(3,4) = 0.
          ea1(4,4) = -ca1
          ca2 = 12.*xmul*d22*w1/w2
          ea2(1,1) = 2.*ca2
          ea2(1,2) = ca2
          ea2(1,3) = -ca2
          ea2(1,4) = -ea2(1,1)
          ea2(2,2) = ea2(1,1)
          ea2(2,3) = ea2(1,4)
          ea2(2,4) = ea2(1,3)
          ea2(3,3) = ea2(1,1)
          ea2(3,4) = ea2(1,2)
          ea2(4,4) = ea2(1,1)
          DO i = 2 , 4
            DO j = 1 , i - 1
              ea(i,j) = ea(j,i)
              ea1(i,j) = ea1(j,i)
              ea2(i,j) = ea2(j,i)
            ENDDO
          ENDDO
          DO i = 1 , 4
            DO j = 1 , 4
              ea(i,j) = ea(i,j) + ea1(i,j) + ea2(i,j)
            ENDDO
          ENDDO
 
          IF ( Iflag==0 ) THEN
C--         if iflag=0, fem is used and the velocity term should be
C           included.
            ca1 = 12.*xmul*v1*w2
            if(AdjFlag==1) ca1 = 12.*xmul*-v1*w2
            ea1(1,1) = -ca1
            ea1(1,2) = ca1
            ea1(1,3) = 0.5*ca1
            ea1(1,4) = -ea1(1,3)
 
            ea1(2,1) = ea1(1,1)
            ea1(2,2) = ea1(1,2)
            ea1(2,3) = ea1(1,3)
            ea1(2,4) = ea1(1,4)
 
            ea1(3,1) = -ca1*0.5
            ea1(3,2) = -ea1(3,1)
            ea1(3,3) = ca1
            ea1(3,4) = -ea1(3,3)
 
            ea1(4,1) = ea1(3,1)
            ea1(4,2) = ea1(3,2)
            ea1(4,3) = ea1(3,3)
            ea1(4,4) = ea1(3,4)
C
C--         Contribution from v2
C
            ca1 = 12.*xmul*v2*w1
            if(AdjFlag==1) ca1 = 12.*xmul*-v2*w1
            ea2(1,1) = -ca1
            ea2(1,2) = -ca1*0.5
            ea2(1,3) = -ea2(1,2)
            ea2(1,4) = ca1
 
            ea2(2,1) = -0.5*ca1
            ea2(2,2) = -ca1
            ea2(2,3) = ca1
            ea2(2,4) = 0.5*ca1
 
            ea2(3,1) = ea2(2,1)
            ea2(3,2) = ea2(2,2)
            ea2(3,3) = ea2(2,3)
            ea2(3,4) = ea2(2,4)
 
            ea2(4,1) = ea2(1,1)
            ea2(4,2) = ea2(1,2)
            ea2(4,3) = ea2(1,3)
            ea2(4,4) = ea2(1,4)
C--         Sum the contributions from v1 and v2
            DO i = 1 , 4
              DO j = 1 , 4
                ea(i,j) = ea(i,j) + ea1(i,j) + ea2(i,j)
              ENDDO
            ENDDO
          ENDIF
 
C--       formulate the Flux Vector
          DO i = 1 , 4
            na = i
            nb = i + 1
            IF ( nb==5 ) nb = 1
            n1 = ng(na)
            n2 = ng(nb)
		  !modified by jianwei xiang, !=0 changed to <delta
      IF((abs(Solflx(n1)) > dalta) .AND. (abs(Solflx(n2)) > dalta)) THEN
              dln = w1*xmul
              IF ( i==2 .OR. i==4 ) dln = w2*xmul
              eb(na) = 12.*(2.0*Solflx(n1) + Solflx(n2))*dln
              eb(nb) = 12.*(Solflx(n1) + 2.0*Solflx(n2))*dln
            ENDIF
          ENDDO
C--       formulate the Bij matrix  (Lumped form)
          cb = 18.*xmul*w2*w1
          DO i = 1 , 4
            eb1(i,i) = cb
          ENDDO
        ENDIF
 
C
C--Formulate Eq. (15) in Yeh et al (1993) at element level.
C
        IF ( Iflag==1 ) THEN
C         -- Modified Methods of Characteristics (T(n) is the moisture
C         content)
          DO i = 1 , nus
            DO j = 1 , nus
              eb(i) = eb(i) + fac2*T(n)*eb1(i,j)*Cpn(ng(j))
     &            - ((1. - Xi)*ea(i,j) + (1.- Xi)*fac3*T(n)*eb1(i,j))     !JSC, add (1. - Xi)*
     &                *Concp(ng(j)) + fac4*BULKD(m)*eb1(i,j)*Cs(ng(j))
              ea(i,j) = Xi*ea(i,j) + fac1*eb1(i,j)*T(n)
            ENDDO
          ENDDO
        ELSE
C--       Finite Element Method
 
          DO i = 1 , nus
            DO j = 1 , nus
              eb(i) = eb(i) + (fac2*T(n)*eb1(i,j) - (1. - Xi)*ea(i,j))
     &                *Concp(ng(j)) + fac3*AK2*BULKD(m)*eb1(i,j)
     &                *Cs(ng(j))
              ea(i,j) = Xi*ea(i,j) + fac1*eb1(i,j)*T(n)
            ENDDO
          ENDDO
        ENDIF
C
C       -- Assemble the global matrices AC and BC
C
        DO i = 1 , nus
          in = ng(i)
          DO j = 1 , nus
            DO k = 1 , Nt(in)
              IF ( Nc(in,k)==ng(j) ) THEN
                Ac(in,k) = Ac(in,k) + ea(i,j)
                GOTO 20
              ENDIF
            ENDDO
 20       ENDDO
          Bc(in) = Bc(in) + eb(i)
        ENDDO
      ENDDO

	!add source term here for adjoint equation
	if (AdjFlag == 1) then
		if (LA == samptime) then
			!on node
              n=lochdata
              Bc(n)=Bc(n)-1./dt*72 ! nus=4 uses 72
		endif
      !else
	!	if (LA-1 == AdjFlag) then
	!		!on node
      !        do n=1,nnode
      !        Bc(n)=Bc(n)+Solflx(n)/dt*72 ! nus=4 uses 72
      !        enddo
	!	endif
      endif
      
C
C--   Call solver to solve [AC] {x} = {BC}
      its = 1
      CALL SPECIFY(Ac,Bc,its,Kodec,Mband,Nd,Nnode,Nt,Concp)
	!modified by Jianwei Xiang, from xi==0
      IF ( abs(Xi) < dalta ) THEN
        DO i = 1 , Nnode
          Conc(i) = Bc(i)/Ac(i,Nd(i))
          Bc(i) = Cs(i)
        ENDDO
      ELSE
    !    CALL ILUCG(Ac,Dec,Bc,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Pvc,Qvc,Rvc,
    ! &             Svc,Xvc,Concp,printmessage)
        ! Orthomin
        CALL ILUCG901(Ac,Bc,Eps,Loc,Mband,Nc,Nd,Nnode,Nt,Concp)
        ! AGMG
        ! Not stable
        !call AGMG(Ac,Bc,Nc,Mband,Nnode,Eps,Concp)
        
        DO i = 1 , Nnode
          Conc(i) = Bc(i)
          Bc(i) = Cs(i)
        ENDDO
      ENDIF
      fac4 = 1./(1. + 0.5*AK2*Dt)
      fac1 = fac4*(1. - Xi)*AK1*Dt
      fac2 = fac4*Xi*AK1*Dt
      fac3 = fac4*(1. - 0.5*AK2*Dt)
 
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
        nus = 4
        IF ( Nodmat(n,4)==0 .OR. Nodmat(n,3)==Nodmat(n,4) ) nus = 3
C       -- Calculate the kinetic fraction of the adsorbed phase
C       concentration. CS.
        DO j = 1 , nus
          i = Nodmat(n,j)
          Cs(i) = T(n)*(fac1*Concp(i) + fac2*Conc(i))/BULKD(m)
     &            + fac3*Bc(i)
        ENDDO
      ENDDO
 
      DO i = 1 , Nnode
        Concp(i) = Conc(i)
      ENDDO
      END SUBROUTINE CONCNT
C***********************************************************************
C-- this subroutine computes the shape functions for rectangular and
C-- triangular elements
C***********************************************************************
 
      SUBROUTINE SHAPE(I,Kd,Ne,Nn,X1,Y1,X,Y,Nod,Nd,Nep,Sf)
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - I
!A INPUT  - KD
!A INPUT  - NE
!A INPUT  - NN
!A OUTPUT - X1
!A OUTPUT - Y1
!A INPUT  - X
!A INPUT  - Y
!A INPUT  - NOD
!A INPUT  - ND
!A OUTPUT - NEP
!A OUTPUT - SF
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MOVE
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  AR       B1       B2       B3       C1       C2       C3
!             DX       DY       J        JJ       K        N1       N2
!             N3       N4       NTRY     NUS      W1       W2       XR
!             YR
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      REAL*8 ar , b1 , b2 , b3 , c1 , c2 , c3 , dx , dy , Sf , w1 , w2 ,
     &     X , X1 , xr , Y , Y1 , yr
      INTEGER I , j , jj , k , Kd , n1 , n2 , n3 , n4 , Nd , Ne , Nep ,
     &        Nn , Nod , ntry , nus
C*** End of declarations inserted by SPAG
      DIMENSION Kd(Nn) , Nod(Nn,32) , Nd(Ne,5) , X(Nn) , Y(Nn) , Sf(4)
 
      ntry = 1
 100  CONTINUE
      DO jj = 1 , 32
        j = Nod(I,jj)
        IF ( j==0 ) GOTO 200
        Nep = j
        n1 = Nd(j,1)
        n2 = Nd(j,2)
        n3 = Nd(j,3)
        n4 = Nd(j,4)
        IF ( n3==n4 .OR. n3==0 ) THEN    !traiangle
          c1 = X(n3) - X(n2)
          c2 = X(n1) - X(n3)
          c3 = X(n2) - X(n1)
          b1 = Y(n2) - Y(n3)
          b2 = Y(n3) - Y(n1)
          b3 = Y(n1) - Y(n2)
          ar = 1./(c3*b2 - c2*b3)
          xr = ar*(X1 - X(n1))
          yr = ar*(Y1 - Y(n1))
          Sf(1) = 1. + b1*xr + c1*yr
          Sf(2) = b2*xr + c2*yr
          Sf(3) = b3*xr + c3*yr
          IF ( Sf(1)>=0 .AND. Sf(2)>=0 .AND. Sf(3)>=0. ) RETURN
        ELSE   !Rectangle
          w1 = X(n2) - X(n1)
          w2 = Y(n4) - Y(n1)
          xr = (X1 - X(n1))/w1
          yr = (Y1 - Y(n1))/w2
          Sf(1) = (1. - xr)*(1. - yr)
          Sf(2) = xr*(1. - yr)
          Sf(3) = xr*yr
          Sf(4) = (1. - xr)*yr
          IF ( Sf(1)>=0 .AND. Sf(2)>=0 .AND. Sf(3)>=0 .AND. Sf(4)>=0 )
     &         RETURN
        ENDIF
      ENDDO
 200  CONTINUE
      IF ( ntry==1 ) THEN
        dx = ABS(X1 - X(I))
        dy = ABS(Y1 - Y(I))
        IF ( dy>dx ) X1 = 2.*X(I) - X1
        IF ( dx>dy ) Y1 = 2.*Y(I) - Y1
        ntry = 2
        GOTO 100
      ENDIF
      DO k = 1 , 4
        Sf(k) = 0.
      ENDDO
      DO jj = 1 , 32
        j = Nod(I,jj)
c       IF(J.EQ.0) GO TO 3! changed by Jim Yeh (5/96)
        IF ( j==0 ) RETURN
                         !changed by Jim Yeh (5/96)
        nus = 4
        IF ( Nd(j,3)==Nd(j,4) .OR. Nd(j,4)==0 ) nus = 3
        DO k = 1 , nus
          IF ( Kd(Nd(j,k))==1 ) THEN
            Sf(k) = 1.
            Nep = j
            RETURN
          ENDIF
        ENDDO
      ENDDO
C
C     changed by Jim Yeh (5/96),  This section causes problems when
C     a constant concentration boundary is specified at the boundary.
C
C     3    DO 40 K=1,4
C     40   SF(K)=0.
C     DO 50 JJ=1,32
C     J=NOD(I,JJ)
C     IF(J.EQ.0) RETURN
C     NUS=4
C     IF(ND(J,3).EQ.ND(J,4).OR.ND(J,4).EQ.0) NUS=3
C     DO 50 K=1,NUS
C     IF(ND(J,K).EQ.I) THEN
C     SF(K)=1.
C     NEP=J
C     RETURN
C     ENDIF
C     50   CONTINUE
      END SUBROUTINE SHAPE
      
      SUBROUTINE SHAPE2(I,Kd,Ne,Nn,X1,Y1,X,Y,Nod,Nd,Nep,Sf)
      IMPLICIT NONE

      REAL*8 ar , b1 , b2 , b3 , c1 , c2 , c3 , dx , dy , Sf , w1 , w2 ,
     &     X , X1 , xr , Y , Y1 , yr
      INTEGER I , j , jj , k , Kd , n1 , n2 , n3 , n4 , Nd , Ne , Nep ,
     &        Nn , Nod , ntry , nus
      DIMENSION Kd(Nn) , Nod(Nn,32) , Nd(Ne,5) , X(Nn) , Y(Nn) , Sf(4)
 
      ! Yu-Li modified. 2020.04.22
      
        j = nep
        n1 = Nd(j,1)
        n2 = Nd(j,2)
        n3 = Nd(j,3)
        n4 = Nd(j,4)
        IF ( n3==n4 .OR. n3==0 ) THEN    !traiangle
          c1 = X(n3) - X(n2)
          c2 = X(n1) - X(n3)
          c3 = X(n2) - X(n1)
          b1 = Y(n2) - Y(n3)
          b2 = Y(n3) - Y(n1)
          b3 = Y(n1) - Y(n2)
          ar = 1./(c3*b2 - c2*b3)
          xr = ar*(X1 - X(n1))
          yr = ar*(Y1 - Y(n1))
          Sf(1) = 1. + b1*xr + c1*yr
          Sf(2) = b2*xr + c2*yr
          Sf(3) = b3*xr + c3*yr
          IF ( Sf(1)>=0 .AND. Sf(2)>=0 .AND. Sf(3)>=0. ) RETURN
        ELSE   !Rectangle
          w1 = X(n2) - X(n1)
          w2 = Y(n4) - Y(n1)
          xr = (X1 - X(n1))/w1
          yr = (Y1 - Y(n1))/w2
          Sf(1) = (1. - xr)*(1. - yr)
          Sf(2) = xr*(1. - yr)
          Sf(3) = xr*yr
          Sf(4) = (1. - xr)*yr
        ENDIF
        
      return
      ENDSUBROUTINE
      
      subroutine find_elem(x5,y5,x,y,nnode,nelem,nodmat,nodel,
     & locate,v2,ii,nep)
      implicit none
      
      integer nelem,nnode,nodmat(nelem,9),nodel(nnode,64),
     & locate(nnode),ii,nep
      real*8 x(nnode),y(nnode),x5,y5,v2
      
      integer i,j,k,m,n
      integer n1,n2,n3,n4
      real*8 x1,y1,x2,y2,x3,y3
      integer nus,nus2,nearest_elem,nearest_node,sta,sen,pn
      real*8 area,area2,area3,area4,dist_min,dist
      logical found_boundary
      
      integer tmp
      real*8 dy
      
      
      ! 
      dist=abs(y(ii)-y5)*2 ! Back tracking distance on y direction
      dy=y(nodmat(1,4))-y(nodmat(1,1)) ! Grid size
      tmp=int(dist/dy) ! Number of row
      if(tmp==0) tmp=1
      
      if(v2<=0) then
          sta=nodel(ii,locate(ii))+tmp*200 ! +50 is for the lower boundary node.
          if(sta>nelem) sta=nelem
          sen=1
          pn=-1
      else
          sta=nodel(ii,1)-tmp*200 ! -50 is for the upper boundary node.
          if(sta<=0) sta=1
          sen=nelem
          pn=1
      endif
      
      dist_min=99999999
      do i=sta,sen,pn
          n1=nodmat(i,1)
          n2=nodmat(i,2)
          n3=nodmat(i,3)
          
          x1=x(n1)
          y1=y(n1)
          x2=x(n2)
          y2=y(n2)
          x3=x(n3)
          y3=y(n3)
          
          nus=4
          IF(NODMAT(i,3)==NODMAT(i,4) .or. NODMAT(i,4).EQ.0) NUS=3
          
          if(nus==4) then
              !if(x5>=x1 .and. y5>=y1 .and. x5<=x3 .and. y5<=y3) then
              if(x5>=x1 .and. y5>=y1) then
                if(x5<=x3 .and. y5<=y3) then
                  nep=i
                  return
                endif
              endif
          elseif(nus==3) then
              area=(x1*(y2-y3)+x2*(y3-y1)+x3*(y1-y2))/2 ! Total area
              area2=(x5*(y2-y3)+x2*(y3-y5)+x3*(y5-y2))/2
              area3=(x1*(y5-y3)+x5*(y3-y1)+x3*(y1-y5))/2
              area4=(x1*(y2-y5)+x2*(y5-y1)+x5*(y1-y2))/2
              
              area=area-area2-area3-area4
              if(area==0) then
                  nep=i
                  return
              endif
          endif
          
          ! If out side the domain, find the nearest element
          if(nus==3) dist=sqrt((x5-x1)**2+(y5-y1)**2+
     &                         (x5-x2)**2+(y5-y2)**2+
     &                         (x5-x3)**2+(y5-y3)**2)
          if(nus==4) dist=sqrt((x5-x1)**2+(y5-y1)**2+
     &                         (x5-x3)**2+(y5-y3)**2)
          if(dist<dist_min) then
              dist_min=dist
              nearest_elem=i
          endif
      enddo
      
      ! If out side the domain, use the nearest element and node
      !nep=nearest_elem
      !! Fine the nearest node
      !dist_min=99999999
      !nus=4
      !IF(NODMAT(nep,3)==NODMAT(nep,4) .or. NODMAT(nep,4).EQ.0) NUS=3
      !do i=1,nus
      !    n=nodmat(nep,i)
      !    x1=x(n)
      !    y1=y(n)
      !    
      !    dist=sqrt((x5-x1)**2+(y5-y1)**2)
      !    if(dist<dist_min) then
      !        dist_min=dist
      !        nearest_node=n
      !    endif
      !enddo
      !x5=x(nearest_node)
      !y5=y(nearest_node)
      
      
      ! If out side the domain, use the nearest element
      ! Find the boundary
      nep=nearest_elem
      nus=4
      IF(NODMAT(nep,3)==NODMAT(nep,4) .or. NODMAT(nep,4).EQ.0) NUS=3
      do i=1,nus
          n1=nodmat(nep,i)
          n2=nodmat(nep,i+1)
          if(i+1>nus) n2=nodmat(nep,1)
          found_boundary=.true.
          
          ! element around n1
          do j=1,locate(n1)
              m=nodel(n1,j) ! element number
              if(m/=nep) then
                  !found_boundary=.false.
                  !exit
              nus2=4
              IF(NODMAT(m,3)==NODMAT(m,4) .or. NODMAT(m,4).EQ.0) NUS2=3
              do k=1,nus2
                  n3=nodmat(m,k)
                  n4=nodmat(m,k+1)
                  if(k+1>nus) n4=nodmat(m,1)
                  
                  ! check whether n1-n2 line is the boundary
                  if(n1==n3 .and. n2==n4) then
                      found_boundary=.false.
                      goto 10
                  elseif(n1==n4 .and. n2==n3) then
                      found_boundary=.false.
                      goto 10
                  endif
              enddo
              endif
          enddo
          ! element around n2
          do j=1,locate(n2)
              m=nodel(n2,j) ! element number
              if(m/=nep) then
                  !found_boundary=.false.
                  !exit
              nus2=4
              IF(NODMAT(m,3)==NODMAT(m,4) .or. NODMAT(m,4).EQ.0) NUS2=3
              do k=1,nus2
                  n3=nodmat(m,k)
                  n4=nodmat(m,k+1)
                  if(k+1>nus) n4=nodmat(m,1)
                  
                  ! check whether n1-n2 line is the boundary
                  if(n1==n3 .and. n2==n4) then
                      found_boundary=.false.
                      goto 10
                  elseif(n1==n4 .and. n2==n3) then
                      found_boundary=.false.
                      goto 10
                  endif
              enddo
              endif
          enddo
10        continue
          if(found_boundary) then
              !continue
              exit
          endif
      enddo
      
      ! Find the nearest point on n1-n2 line
      ! Set n2 to (0,0)
      x1=x(n1)-x(n2)
      y1=y(n1)-y(n2)
      x2=x5-x(n2)
      y2=y5-y(n2)
      
      ! Nearest point on n1-n2 line
      x3=(x1*x2+y1*y2)/(x1*x1+y1*y1)*x1+x(n2)
      y3=(x1*x2+y1*y2)/(x1*x1+y1*y1)*y1+y(n2)
      
      if((x3>=x(n1) .and. x3<=x(n2) .and. y3>=y(n1) .and. y3<=y(n2)) 
     & .or.
     &   (x3<=x(n1) .and. x3>=x(n2) .and. y3<=y(n1) .and. y3>=y(n2))) 
     & then
          ! Inside the n1-n2 line
          x5=x3
          y5=y3
      else
          ! Out side the n1-n2 line, use the nearest node
          dist=sqrt((x3-x(n1))**2+(y3-y(n1))**2)
          dist_min=sqrt((x3-x(n2))**2+(y3-y(n2))**2)
          if(dist<=dist_min) then
              x5=x(n1)
              y5=y(n1)
          else
              x5=x(n2)
              y5=y(n2)
          endif
      endif
      
      return
      endsubroutine
      
      subroutine find_elem2(x5,y5,x,y,nnode,nelem,nodmat,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny)
      implicit none
      
      integer nelem,nnode,nodmat(nelem,9),nep
      real*8 x(nnode),y(nnode),z(nnode),x5,y5,z5
      
      integer i,j,k,m,n
      real*8 x1,y1,z1
      real*8 maxx,minx,maxy,miny
      integer nus,nearest_elem(3),nearest_node
      real*8 dist_min,dist
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(Nelem,3) ! Link MatCenter to element number

      ! Yu-Li modified. 2020.04.22
      
      ! Find the nearest element
      dist_min=99999999
      do i=1,nx
          dist=abs(x5-CompElemCenterValue(i,1))
          if(dist<dist_min) then
              dist_min=dist
              nearest_elem(1)=i
          endif
      enddo
      dist_min=99999999
      do i=1,ny
          dist=abs(y5-CompElemCenterValue(i,2))
          if(dist<dist_min) then
              dist_min=dist
              nearest_elem(2)=i
          endif
      enddo
      !dist_min=99999999
      !do i=1,nz
      !    dist=abs(z5-CompElemCenterValue(i,3))
      !    if(dist<dist_min) then
      !        dist_min=dist
      !        nearest_elem(3)=i
      !    endif
      !enddo
      
      nep=CompElemCenter2(nearest_elem(1),nearest_elem(2),nz)
      
      ! Check whether x5,y5,z5 is in the domain or not.
      ! Assume brick domain
      if(x5>maxx .or. x5<minx .or. y5>maxy .or. y5<miny) then
    !  if(x5>maxx .or. x5<minx .or. y5>maxy .or. y5<miny
    ! & .or. z5>maxz .or. z5<minz) then
          continue
      else
          return
      endif
      
      ! If out side the domain, replace x5, y5, z5 to the nearest node
      ! Fine the nearest node
      dist_min=99999999
      nus=4
      IF(NODMAT(nep,3)==NODMAT(nep,4) .or. NODMAT(nep,4).EQ.0) NUS=3
      do i=1,nus
          n=nodmat(nep,i)
          x1=x(n)
          y1=y(n)
          !z1=z(n)
          
          !dist=sqrt((x5-x1)**2+(y5-y1)**2+(z5-z1)**2)
          dist=sqrt((x5-x1)**2+(y5-y1)**2)
          if(dist<dist_min) then
              dist_min=dist
              nearest_node=n
          endif
      enddo
      x5=x(nearest_node)
      y5=y(nearest_node)
      !z5=z(nearest_node)
      
      return
      endsubroutine
      