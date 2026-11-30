C***********************************************************************
C-- this subroutine forms the element matrices and assembles them
C-- consistent or lumped scheme can be used to evaluate B matrix
C***********************************************************************
 
      SUBROUTINE MATRIX(Cang,Gl,Dt,Gr,Ids,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,Nc,Nelem,Nels,Nnode,Nodmat,Ns,Nt,Nvar,P,
     &                  Ppp,P1,Q,Qs,Sang,X,Xi1,Xi2,Y,Iconv,Qin,Qout,
     &                  Qtot,Vol,unconfined)
      use material
	IMPLICIT NONE
!*--********************************************************************
!A INPUT  - CANG
!A OUTPUT - GL
!A INPUT  - DT
!A OUTPUT - GR
!A INPUT  - IDS
!A INPUT  - ITS
!A INPUT  - KFLTYP
!A INPUT  - KODE
!A INPUT  - KSTDY
!A INPUT  - LUMP
!A INPUT  - MBAND
!A INPUT  - NC
!A INPUT  - NELEM
!A INPUT  - NELS
!A INPUT  - NNODE
!A INPUT  - NODMAT
!A INPUT  - NS
!A INPUT  - NT
!A INPUT  - NVAR
!A INPUT  - P
!A INPUT  - PPP
!A INPUT  - P1
!A INPUT  - Q
!A INPUT  - QS
!A INPUT  - SANG
!A INPUT  - X
!A INPUT  - XI1
!A INPUT  - XI2
!A INPUT  - Y
!A INPUT  - ICONV
!A OUTPUT - QIN
!A OUTPUT - QOUT
!A OUTPUT - QTOT
!A OUTPUT - VOL
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       SE       XCM      XK
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  /MAT/    SATK     SS       WCR      WCS
! local vars  A        A1       A2       AREA     AREA2    BI
!             BPSI     CA       CA11     CA21     CA22     CB1
!             CB2      CB4      CF       CF1      CF2      CG       CI
!             CMUL     COND1    COND2    COND21   COS2     CP
!             CPSI     CSTORE   CVOL     DA       DC       DELP     DF
!             DK11     DK21     DK22     DLN      DP       DPK1
!             DPK2     EL       ER       F        FLUX     I        IN
!             IWET     J        JN       K        M        N        N1
!             N2       NA       NB       NG       NJ       NODS
!             NUS      PC       PG       PH       PI2      PK1
!             PK2      PPK1     PPK2     PSI1     PSI11    PSI12
!             PSI13    PSI2     PSI22    PSI3     PSI33    PSI4
!             PSI5     PSI6     QMUL     QMULT    QN       RR
!             SIN2     STORENOW STOREPREV         SUM      W1       W2
!             WCE      XK11     XK21     XK22     XMUL
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      REAL*8 a,a1,a2,area,
     &     area2,bi,bpsi,ca,ca11,
     &     ca21,ca22,Cang
      REAL*8 cb1,cb2,cb4,cf,cf1,cf2,cg,ci,cmul,cond1,
     &     cond2,cond21,cos2,cp,cpsi,cstore,cvol,da,dc,
     &     delp
      REAL*8 df,dk11,dk21,dk22,dln,dp,dpk1,
     &     dpk2,Dt,el,er,f,flux,P,P1,pc,pg
      REAL*8 ph,pi2,pk1,pk2,ppk1,ppk2,Ppp,psi1,
     &     psi11,psi12,psi13,psi2,psi22,psi3,psi33,psi4,
     &     psi5,psi6,Q
      REAL*8 Qin,qmul,qmult,qn,Qout,Qs,Qtot,rr,Sang,
     &     SE,sin2,storenow,storeprev,sum,
     &     Vol,w1,w2
      REAL*8 wce,X,XCM,Xi1,Xi2,XK,xk11,xk21,
     &     xk22,xmul,Y
      INTEGER Iconv,Ids,Its,iwet,jn,
     &        Kfltyp,Kode,Kstdy,Lump,m,Mband,n,n1,n2,
     &        na
      integer i,j,k,in
      INTEGER nb,Nc,Nelem,Nels,ng,nj,Nnode,Nodmat,nods,
     &        Ns,NSL,Nt,nus,Nvar
C*** End of declarations inserted by SPAG
 	
      REAL*8 Gl,Gr
 
      DIMENSION Cang(Nelem),Gl(Nnode,Mband),Gr(Nnode),Kode(Nnode),
     &          Nc(Nnode,Mband),Nels(Ns),Nodmat(Nelem,5),
     &          Nt(Nnode),P(Nnode),Ppp(Nnode),P1(Nnode),Q(Nnode),
     &          Qs(Ns),Sang(Nelem),X(Nnode),Y(Nnode),
     &          flux(Nnode)
 
      DIMENSION a(4,4),a1(4,4),a2(4,4),bi(3),ci(3),cg(4),
     &          da(4,4),dc(4),dk11(4),dk22(4),dk21(4),df(4,4),
     &          dp(4),el(4,4),f(4),ng(4),pg(4),qn(4),
     &          er(4),xk11(4),xk22(4),xk21(4)
	REAL(8), PARAMETER :: dalta = 1.d-10
      
      ! Horizontal unconfined aquifer
      integer unconfined
      
      
	pi2 = 2.*3.14159
	 !axisymmetrical flow JY 11/16/03
      !!! yu-li
      ! Actually the axisymmetric flow is identical with 1-D model if the parameters are modified by 
      ! parameter*2*pi*r. parameter: K and Ss. r: distance to the origin.
      DO i = 1 , Nnode
        flux(i) = 0.
        Gr(i) = 0.
      ENDDO
      DO j = 1 , Mband
        DO i = 1 , Nnode
          Gl(i,j) = 0.
        ENDDO
      ENDDO

      !!!Notice that the Matrix form of flow equation for Netwon Raphsaon and Picard method were derived by two steps. 
      !First step is to derive K matrix and save in er and el vectors. 
      !Next, storage term is derived and saved in el and er vectors, too. 
       
C---------------------------------------------------------------------
C     Element Loop
C---------------------------------------------------------------------
 
      DO n = 1 , Nelem
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = Nodmat(n,5)             !col Data from element.dat. Column 5 denotes material number.
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
        
C--     determine if this is a triangular or rectangular element
        nus = 4
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3
C--     initialize ER(I) array --   Element matrix of the right-hand
C--     side EL(I,J) array -- ELement matrix of the left-hand side.
 
        DO i = 1 , nus
C--       NG is the global node number
          ng(i) = Nodmat(n,i)       ! node number of the node i of element n
          er(i) = 0.
          f(i) = 0.
          DO j = 1 , nus
            el(i,j) = 0.
          ENDDO
        ENDDO        
 
C--     determine unsaturated variables for corner nodes
        iwet = 0            !saturation switch 1=saturated, 0= unsaturated
        sin2 = Sang(n)*Sang(n)		! sin*sin
        cos2 = Cang(n)*Cang(n)        ! cos*cos
 
        DO k = 1 , nus
          i = ng(k)                    ! get node number
          pg(k) = P(i)                 ! get pressure head on node i. pg(k)=P(ng(k))
C--       determine the principal unsaturated conductivity PK11, and
C--       PK22 and the moisture capacity term CG(K)
C--       if this node is saturated
          IF ( pg(k)>=0. ) THEN
            ! Saturated
            cg(k) = 0.                 !  moisture capacity for P-S curve
            iwet = 1
            
            ! Yu-Li 2017.10.20
            ! If the domain is horizontal and the aquifer is unconfined.
            ! Hydraulic Transmissivity is the depth average from 
            ! the water table to the bottom of well screen.
            if(Kfltyp==0 .and. unconfined==1) then
                pk1 = SATK(1,m) * pg(k) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * pg(k) ! Hydraulic Transmissivity
            else
                pk1 = SATK(1,m)            ! 1:  orginal direction 1, m: material
                pk2 = SATK(2,m)            ! 2:  orginal direction 2
            endif
          ELSE
C--         if the node is unsaturated
            ! Yu-Li 2017.10.20
            ! No need to modify for the horizontal unconfined aquifer.
            ! This is because moisture capacity curve C(h) is the depth average from 
            ! the ground surface to the bottom of well screen.
            pk1 = XK(pg(k),m,1)
            pk2 = XK(pg(k),m,2)
            cg(k) = XCM(pg(k),m)       ! parameter of P-S curve
          ENDIF
      
C--     determine Specific sotrage or specific yield
        ! Yu-Li 2017.10.20
        ! If the domain is horizontal and the aquifer is unconfined.
        ! Specific yield is the depth average from 
        ! the water table to the bottom of well screen.
        if(Kfltyp==0 .and. unconfined==1) then
	    !avghead=0.
          !do i=1,nus
          !  avghead=avghead+pg(i)
          !enddo
          !avghead=avghead/real(nus)
          !
          !cmul = SS(m)*avghead+wcs(m) ! Specific yield
          cmul = wcs(m) ! Simplified Specific yield
        else
          cmul = SS(m) ! Specific storage
        endif
 
C--       determine saturated/unsaturated conductivity tensor
          xk11(k) = pk1*cos2 + pk2*sin2            ! Kxx
          xk22(k) = pk1*sin2 + pk2*cos2            ! Kyy
          xk21(k) = (pk1 - pk2)*Sang(n)*Cang(n)    ! Kxy
C--       compute the derivatives
          IF ( Its==2 ) THEN
C--         determine the change in PSI from previous time level
            dp(k) = P(i) - P1(i)                    !P1 : initial pressure head
C--         chord slope method to determine the derivative
            dc(k) = 0.0
            dk11(k) = 0.0
            dk22(k) = 0.0
            dk21(k) = 0.0
            pc = P(i)                               ! pc: current head at time step t
            IF ( pc>=0.0 ) pc = 0.                  ! ???????? why 0
            ph = Ppp(i)                             ! ph: head at time step t-1 
            IF ( ph>=0.0 ) ph = 0.                  ! ???????? why 0?
            delp = pc - ph
	!modified by jianwei xiang from delp ne 0.0   ! Sentivity computed by difference method
            IF ( abs(delp) > dalta ) THEN
              ppk1 = XK(ph,m,1)                     ! ppk1: k at direction 1 at time step t-1, why unsaturated ?
              ppk2 = XK(ph,m,2)                     ! ppk2: k at direction 2 at time step t-1, How about saturated ?
              cp = XCM(ph,m)
              dpk1 = (pk1 - ppk1)/delp              ! [k(t)-k(t-1)]/[p(t)-p(t-1)] at direction 1
              dpk2 = (pk2 - ppk2)/delp
              dc(k) = (cg(k) - cp)/delp
             ! Moisture change per unit presusre change
              dk11(k) = dpk1*cos2 + dpk2*sin2       !transfer to golabl coordinate
              dk22(k) = dpk1*sin2 + dpk2*cos2
              dk21(k) = (dpk1 - dpk2)*Sang(n)*Cang(n)
            ENDIF
          ENDIF
        ENDDO
 
 
 
C--------------------------------TRIANGULAR ELEMENT--------------------------------------
C--     compute element matrices for triangular element (multiplied by
C       180)		! 180 for stabilize purpose.
        IF ( nus==3 ) THEN
                        ! ci: the distance on X direction between two adjacent nodes
          ci(1) = X(ng(3)) - X(ng(2))
          ci(2) = X(ng(1)) - X(ng(3))
          ci(3) = X(ng(2)) - X(ng(1))
          bi(1) = Y(ng(2)) - Y(ng(3))
             ! bi: the distance on Y direction between two adjacent nodes
          bi(2) = Y(ng(3)) - Y(ng(1))
          bi(3) = Y(ng(1)) - Y(ng(2))
          xmul = 1.
C--       for axisymmetric flow multiply by the radius
          IF ( Kfltyp==1 ) xmul = (X(ng(1)) + X(ng(2)) + X(ng(3)))/3*pi2             ! vertical axisymmetric flow
          area2 = ci(3)*bi(2) - ci(2)*bi(3)      !area2 = 2 * area
C--       determine the sum of hydraulic conductivity values
          cond1 = xk11(1) + xk11(2) + xk11(3)		    ! Sum of Kxx of all the nodes in the given element.
          cond2 = xk22(1) + xk22(2) + xk22(3)		    ! Sum of Kyy of all the nodes in the given element.
          cond21 = xk21(1) + xk21(2) + xk21(3)		! Sum of Kxy of all the nodes in the given element.
C--       compute the elements of the coefficient matrix, Aij, conductivity matrix, Dr.Zha's FEM lecture
          ca = 30./area2                         !180*(Ksum/3)/2/(area2) also means: 1/(4A),area2 = double area, 180 for stabilize
          DO i = 1 , 3
            DO j = i , 3
              a(i,j) = ca*(cond1*bi(i)*bi(j) + cond21*(bi(i)*ci(j) + bi(      !ca: 180*(Ksum/3)/2(area2) also means: 1/4A, 180 for stabilize                     
     &                 j)*ci(i)) + cond2*ci(i)*ci(j))	! a(i,j) see Dr. Yeh's lecture Yeh_2d_unsat_FEM_formulation.pdf p.32
            ENDDO
          ENDDO
          IF ( Its==2 ) THEN	!Newton-Raphson scheme
C--         compute the derivative of aij wrt psi at each nodes of the
C           element
            bpsi = ca*(bi(1)*pg(1) + bi(2)*pg(2) + bi(3)*pg(3)) ! calculate weighted psi in advance for computing dacompute psi
            cpsi = ca*(ci(1)*pg(1) + ci(2)*pg(2) + ci(3)*pg(3)) ! note 'ca' added here for compute psi
            DO i = 1 , 3
              DO j = 1 , 3
                da(i,j) = dk11(j)*bi(i)*bpsi + dk21(j)                     !dk11 = dk/dp; da =dk/dp * dp
     &                    *(bi(i)*cpsi + ci(i)*bpsi) + dk22(j)*ci(i)       !da derived for Netwon Raphson (1st step), 'da' see Yeh's lecture p34p9-10  
     &                    *cpsi
              ENDDO
            ENDDO
          ENDIF
C--       compute the gravity term Fij for vertical flow; dK/dz*[d(suction)/ dz+1], compute the coefficient matrix for "1"->dK/dz, a one order weight only
          IF ( Kfltyp>=1 ) THEN       ! vertical flow
            cf = 30.                  !180*(1/2)*[(1/3)*Ksum21*bi+(1/3)*Ksum21*ci]
            DO i = 1 , 3
              f(i) = cf*(cond21*bi(i) + cond2*ci(i))
            ENDDO
            IF ( Its==2 ) THEN	!Newton-Raphson scheme
C--           compute the derivatives of Fij wrt psi(i), df denotes df/dp
              DO i = 1 , 3
                DO j = 1 , 3
                  df(i,j) = cf*(dk21(j)*bi(i) + dk22(j)*ci(i))  !df denotes df/dp, used for Netwon Raphson 
                ENDDO
              ENDDO
            ENDIF
          ENDIF
c--------------------------------End of Triangular Element--------------------------------
        ELSE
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
          IF ( Nvar==0 ) THEN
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
            ca11 = 6.*w2/w1 !ca 11, not LL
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

c----------------------!compute da for Newton-Raphson------------------ 
          IF ( Its==2 ) THEN                      !Newton-Raphson scheme
C--         compute the derivative of aij wrt psi at each node of the
C           element  !why 6 nodes ? 6 direction ? 
            IF ( Nvar==0 ) THEN
              psi1 = ca11*(2.*pg(1) - 2.*pg(2) - pg(3) + pg(4))
              psi2 = -ca11*(pg(1) - pg(2) - 2.*pg(3) + 2.*pg(4))
              psi3 = ca21*(pg(1) - pg(3))
              psi4 = ca21*(pg(4) - pg(2))
              psi5 = ca22*(2.*pg(1) + pg(2) - pg(3) - 2.*pg(4))
              psi6 = ca22*(pg(1) + 2.*pg(2) - 2.*pg(3) - pg(4))
              DO j = 1 , 4
                da(1,j) = dk11(j)*psi1
                da(3,j) = dk11(j)*psi2
                a1(1,j) = dk21(j)*psi3
                a1(2,j) = dk21(1)*psi4
                a1(3,j) = -a1(1,j)
                a1(4,j) = -a1(2,j)
                a2(1,j) = dk22(j)*psi5
                a2(2,j) = dk22(j)*psi6
              ENDDO
            ELSE
              psi11 = ca11*(3.*pg(1) - 3.*pg(2) - pg(3) + pg(4))
              psi13 = ca11*(pg(1) - pg(2) - pg(3) + pg(4))
              psi33 = -ca11*(pg(1) - pg(2) - 3.*pg(3) + 3.*pg(4))
              da(1,1) = dk11(1)*psi11
              da(1,2) = dk11(2)*psi11
              da(1,3) = dk11(3)*psi13
              da(1,4) = dk11(4)*psi13
              da(3,1) = -dk11(1)*psi13
              da(3,2) = -dk11(2)*psi13
              da(3,3) = dk11(3)*psi33
              da(3,4) = dk11(4)*psi33
              a1(2,1) = -ca21*dk21(1)
     &                  *(2.*pg(1) + 4.*pg(2) - pg(3) - 5.*pg(4))
              a1(4,1) = -ca21*dk21(1)
     &                  *(2.*pg(1) - 5.*pg(2) - pg(3) + 4.*pg(4))
              a1(3,1) = a1(2,1) + a1(4,1)
              a1(1,1) = -2.*a1(3,1)
              a1(1,2) = ca21*dk21(2)
     &                  *(4.*pg(1) + 2.*pg(2) - 5.*pg(3) - pg(4))
              a1(3,2) = -ca21*dk21(2)
     &                  *(5.*pg(1) - 2.*pg(2) - 4.*pg(3) + pg(4))
              a1(4,2) = a1(1,2) + a1(3,2)
              a1(2,2) = -2.*a1(4,2)
              a1(2,3) = ca21*dk21(3)
     &                  *(pg(1) - 4.*pg(2) - 2.*pg(3) + 5.*pg(4))
              a1(4,3) = ca21*dk21(3)
     &                  *(pg(1) + 5.*pg(2) - 2.*pg(3) - 4.*pg(4))
              a1(1,3) = a1(2,3) + a1(4,3)
              a1(3,3) = -2.*a1(1,3)
              a1(1,4) = ca21*dk21(4)
     &                  *(4.*pg(1) - pg(2) - 5.*pg(3) + 2.*pg(4))
              a1(3,4) = -ca21*dk21(4)
     &                  *(5.*pg(1) + pg(2) - 4.*pg(3) - 2.*pg(4))
              a1(2,4) = a1(1,4) + a1(3,4)
              a1(4,4) = -2.*a1(2,4)
              psi11 = ca22*(3.*pg(1) + pg(2) - pg(3) - 3.*pg(4))
              psi12 = ca22*(pg(1) + pg(2) - pg(3) - pg(4))
              psi22 = ca22*(pg(1) + 3.*pg(2) - 3.*pg(3) - pg(4))
              a2(1,1) = dk22(1)*psi11
              a2(1,2) = dk22(2)*psi12
              a2(1,3) = dk22(3)*psi12
              a2(1,4) = dk22(4)*psi11
              a2(2,1) = dk22(1)*psi12
              a2(2,2) = dk22(2)*psi22
              a2(2,3) = dk22(3)*psi22
              a2(2,4) = dk22(4)*psi12
            ENDIF
 
            DO i = 1 , 4
              da(2,i) = -da(1,i)
              da(4,i) = -da(3,i)
              a2(3,i) = -a2(2,i)
              a2(4,i) = -a2(1,i)
            ENDDO
            DO i = 1 , 4
              DO j = 1 , 4
                da(i,j) = da(i,j) + a1(i,j) + a2(i,j)
              ENDDO
            ENDDO
          ENDIF                              !End of Newton-Raphson
!-------------End of computing 'da' for recutangule element -------- 

C--       compute the gravity term Fij for vertical flow
          IF ( Kfltyp>=1 ) THEN
            IF ( Nvar==0 ) THEN
              cf1 = 18.*w2*(xk21(1) + xk21(2) + xk21(3) + xk21(4))
              cf2 = 18.*w1*(xk22(1) + xk22(2) + xk22(3) + xk22(4))
              f(1) = -cf1
              f(2) = cf1
              f(3) = cf1
              f(4) = -cf1
              qn(1) = -cf2
              qn(2) = -cf2
              qn(3) = cf2
              qn(4) = cf2
            ELSE
              cf1 = 12.*w2
              cf2 = 12.*w1
              f(1) = -cf1*(2.*xk21(1) + 2.*xk21(2) + xk21(3) + xk21(4))
              f(2) = -f(1)
              f(3) = cf1*(xk21(1) + xk21(2) + 2.*xk21(3) + 2.*xk21(4))
              f(4) = -f(3)
              qn(1) = -cf2*(2.*xk22(1) + xk22(2) + xk22(3) + 2.*xk22(4))
              qn(2) = -cf2*(xk22(1) + 2.*xk22(2) + 2.*xk22(3) + xk22(4))
              qn(3) = -qn(2)
              qn(4) = -qn(1)
            ENDIF
            DO i = 1 , 4
              f(i) = f(i) + qn(i)
            ENDDO
            IF ( Its==2 ) THEN			!stoarge term for Newton-Raphson scheme; accumlate on er and el
C--           compute the derivatives of Fij wrt psi(i)
              IF ( Nvar==0 ) THEN
                cf1 = 18.*w2
                cf2 = 18.*w1
                DO j = 1 , 4
                  df(1,j) = -cf1*dk21(j)
                  df(3,j) = -df(1,j)
                  a1(1,j) = -cf2*dk22(j)
                  a1(2,j) = a1(1,j)
                ENDDO
              ELSE
                df(1,1) = -2.*cf1*dk21(1)
                df(1,2) = -2.*cf1*dk21(2)
                df(1,3) = -cf1*dk21(3)
                df(1,4) = -cf1*dk21(4)
                df(3,1) = -.5*df(1,1)
                df(3,2) = -.5*df(1,2)
                df(3,3) = -2.*df(1,3)
                df(3,4) = -2.*df(1,4)
                a1(1,1) = -2.*cf2*dk22(1)
                a1(1,2) = -cf2*dk22(2)
                a1(1,3) = -cf2*dk22(3)
                a1(1,4) = -2.*cf2*dk22(4)
                a1(2,1) = .5*a1(1,1)
                a1(2,2) = 2.*a1(1,2)
                a1(2,3) = 2.*a1(1,3)
                a1(2,4) = .5*a1(1,4)
              ENDIF
              DO i = 1 , 4
                df(2,i) = -df(1,i)
                df(4,i) = -df(3,i)
                a1(3,i) = -a1(2,i)
                a1(4,i) = -a1(1,i)
              ENDDO
              DO i = 1 , 4
                DO j = 1 , 4
                  df(i,j) = df(i,j) + a1(i,j)
                ENDDO
              ENDDO
            ENDIF
          ENDIF
        ENDIF
C-------------------------------------END OF RECTANGULAR ELEMENT-------------------------------------
 
 
 
        DO i = 2 , nus
           !add the matrix value that did not comput in the previous process; symmetry
          DO j = 1 , i - 1
            a(i,j) = a(j,i)
          ENDDO
        ENDDO
 
C--     include flux boundary conditions and unit gradient
        DO i = 1 , nus
          qn(i) = 0.0
        ENDDO
        qmul = 30.                 !triangle 180/6
        IF(nus==4) qmul = 24.      !rectangle 144/6
 
        DO i = 1 , nus
      !compute the gradient between any of the two neighbor nodes within an element 
          na = i
          nb = i + 1
          IF ( i==nus ) nb = 1
          n1 = ng(na)                  !ng: node number
          n2 = ng(nb)
          dln = SQRT((X(n1) - X(n2))**2 + (Y(n1) - Y(n2))**2)            ! dln used to estimate the amount of the flux passing through the link ->(n1,n2) with the length of ln
                                                                         ! dln = length between two neighbor nodes.
          IF ( Kode(n1)== - 1 .AND. Kode(n2)== - 1 ) THEN
                                                  !unit gradient condition
            qn(na) = -qmul*(2.0*xk22(na) + xk22(nb))*dln     ! ??
            qn(nb) = -qmul*(xk22(na) + 2.0*xk22(nb))*dln
      !?? gradient formula??

	    !modifyed by jianwei xiang for q(n1)>0
	    !here we both incorporate the flux boundary and prescribed head boudanry
	    !because the flux on the prescribed head may not be zero.
	    !however, it doesn't matter.In the subroutine SPECIFY, we will
	    !reconsider the prescibed head boundary.
	    !comment by Deqiang, July 16,2008
          ELSEIF ( (abs(Q(n1)) > dalta) .AND. (abs(Q(n2)) > dalta)) THEN
                                                    !flux boundary
              ! May have problems if we would like to apply Q through boundary condition for the inside node. Yu-Li 2017.10.02
            qn(na) = qmul*(2.0*Q(n1) + Q(n2))*dln
            !See Yeh's lecture Yeh_2d_unsat_FEM_formulation.pdf, P40.
            qn(nb) = qmul*(Q(n1) + 2.0*Q(n2))*dln
 
!           below are fluxes calculation for mass balance only

            flux(n1) = flux(n1) + qn(na)/qmul/6*xmul
                  !accumulate the flux of nodes of an element
                  !divide 180 for triangle or 144 for rectangle
            flux(n2) = flux(n2) + qn(nb)/qmul/6*xmul
!          else
!           flux(n1)=flux(n1)+qn(na)/qmul/6  !if a flux boundary
!           flux(n2)=flux(n2)+qn(nb)/qmul/6
!	          endif
          ENDIF
        ENDDO
 
C--     construct element ER and EL matrices
C--     steady state flow    ----
                             !Creat matrix AX=B for using Picard Iteration to solve X: h 
        IF ( Its==1 ) THEN  !Notice that the AX=B formaed by the flow equation with 'time discretiztion '!Picard Iteration
!Picard Iteration {first step for K matrix}
          DO i = 1 , nus

            DO j = 1 , nus
              er(i) = er(i) - Xi2*a(i,j)*xmul*P1(ng(j))
       !?? B matrix, e: element, r: right hand side,           ! Xi2=0 for fully implicit                    !xmul coefficient
              el(i,j) = el(i,j) + a(i,j)*xmul*Xi1              ! A matrix, e: element, l: left hand side, Xi1 =1 for steady state
            ENDDO
            er(i) = er(i) + xmul*(f(i) - qn(i))
                                       !add gravity term and flux terms
          ENDDO
        ELSE                           !Newton-Raphson scheme { K matrix for first step derivation}
          DO i = 1 , nus
            DO j = 1 , nus
              er(i) = er(i) + a(i,j)*xmul*pg(j)*Xi1 - a(i,j)                                !Steady state, er = 0         
     &                *xmul*P1(ng(j))*Xi2                                                   ! Xi2=0 for fully implicit 
              el(i,j) = el(i,j) + xmul*(Xi1*(a(i,j) + da(i,j)) + df(i,j)                    ! Xi1=1 for fully implicit 
     &                  )
            ENDDO
            er(i) = er(i) + xmul*(f(i) - qn(i))
                                         !add gravity term and flux terms
         !ER(I)=ER(I)+XMUL*(F(I))-QN(I) !modified for axisymmetric flow
          ENDDO
        ENDIF
        IF ( Kstdy/=1 ) THEN     !if steady flow jump over to 1
 
 
 
C------------------------------------------------------------------------
C         Transient flow  (start to derive storage term)
C------------------------------------------------------------------------
C--       initialize B and DB matrices
 ! B: Storage term 
          DO i = 1 , nus
            DO j = 1 , nus
              a(i,j) = 0.
              da(i,j) = 0.
            ENDDO
          ENDDO

 
 
C--------------------------------TRIANGULAR ELEMENT------------------------
 
C--       formulate the Bij matrix for triangular element (stored in A)
          IF ( nus==3 ) THEN
c	          AREA2=2.*AREA2/DT
            area2 = area2/Dt
            
!            IF ( Lump==2 ) THEN
!C--           Lumped scheme similar to finite difference  (1/3 from
!C             each node)
!              cb1 = 30.*area2
!              cb2 = iwet*30.*area2*cmul
!              a(1,1) = cb1*cg(1) + cb2
!              a(2,2) = cb1*cg(2) + cb2
!              a(3,3) = cb1*cg(3) + cb2
!              IF ( Its==2 ) THEN
!                DO i = 1 , 3
!                  da(i,i) = cb1*dp(i)*dc(i)
!                ENDDO
!              ENDIF
!            ENDIF

 ! for diagonal lump scheme, using the same method as for rectangular
 ! when using Newton-Raphson, mixed-Richards forms is used.
 ! revised by Deqiang Mao, July 17,2008
 !#######################################################################
            IF ( Lump==2 ) THEN
C             diagonal lumping(finite difference)
              cb1 = 30.*area2
              cb2 = iwet*30.*area2*cmul
              IF ( Its==1 ) THEN             !Picard Iteration
                cvol = 0.0
                a(1,1) = cb1*cg(1) + cb2
                a(2,2) = cb1*cg(2) + cb2
                a(3,3) = cb1*cg(3) + cb2
                wce = WCS(m) - WCR(m)
       !saturated water content minus residual water content
                DO i = 1 , 3
C----             check the pressure at the current time level, p.
                  IF ( P(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storenow = (SS(m)*P(ng(i)) + WCS(m))*P(ng(i))
                    else
                      storenow = SS(m)*P(ng(i)) + WCS(m)!WCS(m)  !   by deqiang
                    endif
                  ELSE                                  !june 12,2008
                    !unsaturated
                    storenow = SE(P(ng(i)),m)*wce + WCR(m)        ! When set up the material, P-S curve need to be defined at first.
                  
                  ENDIF                                           ! h was used to get Se. water content is derived from the above equation
C----             check the pressure at the previous time level, p1.   Se =(WC-WCR)/(WCS-WCR)
                  IF ( P1(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storeprev = (SS(m)*P1(ng(i)) + WCS(m))*P1(ng(i))
                    else
                      storeprev = SS(m)*P1(ng(i)) + WCS(m)!WCS(m) !
                    endif
                  ELSE
                    !unsaturated
                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
                  ENDIF
                  
                  !cstore : !!change in storage at this node over a delta t
                  cstore = storenow - storeprev
                  
                  !mass balance only.
                  cvol = cvol + cstore*Dt/3.0
                      !what does cvol mean ?
                ENDDO
                ! for mass balance only
                rr = area2/2.0*1.0 ! for triangular, area2 is double area.
                IF ( Kfltyp==1 ) rr = area2/2.0*xmul !then,should divided by 2
                Vol = Vol + cvol*rr
                
              elseIF ( Its==2 ) THEN !Newton-Raphson !Mixed Richards'equation
                cvol = 0.0
                wce = WCS(m) - WCR(m)
                DO i = 1 , 3
C----             check the pressure at the current time level, p.
                  IF ( P(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storenow = (SS(m)*P(ng(i)) + WCS(m))*P(ng(i))
                    else
                      storenow = SS(m)*P(ng(i)) + WCS(m)  !WCR(m)
                    endif
                  ELSE
                    !unsaturated
                    storenow = SE(P(ng(i)),m)*wce + WCR(m)
                  ENDIF
C----             check the pressure at the previous time level, p1.
                  IF ( P1(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storeprev = (SS(m)*P1(ng(i)) + WCS(m))*P1(ng(i))
                    else
                      storeprev = SS(m)*P1(ng(i)) + WCS(m) !WCR(m)
                    endif
                  ELSE
                    !unsaturated
                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
                  ENDIF
                  cstore = storenow - storeprev
                  cvol = cvol + cstore*Dt/3.0
                  a(i,i) = cb1*cstore
                ENDDO
                rr = area2/2.0*1.0
                IF ( Kfltyp==1 ) rr = area2/2.0*xmul
                Vol = Vol + cvol*rr
C--             compute the derivative of Bij wrt psi at each node of the element
                DO i = 1 , 3
                  !da(i,i) = cb1*((cg(i))+iwet*ss(m)) ! Modified by yu-li 2017.10.24
                  da(i,i) = cb1*((cg(i))+iwet*cmul)   ! Modified by yu-li 2017.10.24
                ENDDO
              ENDIF
            ENDIF
 
 !########################################################################
 ! end of revision for lump==2 scheme.
            
            
            
            IF ( Lump==1 .AND. Nvar==1 ) THEN
C--           Lumped scheme, with linear K
              cb1 = 7.5*area2
              cb2 = iwet*30.*area2*cmul
              a(1,1) = cb1*(2.*cg(1) + cg(2) + cg(3)) + cb2
              a(2,2) = cb1*(cg(1) + 2.*cg(2) + cg(3)) + cb2
              a(3,3) = cb1*(cg(1) + cg(2) + 2.*cg(3)) + cb2
              IF ( Its==2 ) THEN
                DO i = 1 , 3
                  DO j = 1 , 3
                    da(i,j) = cb1*dp(i)*dc(j)
                    IF ( i==j ) da(i,j) = 2.*da(i,j)
                  ENDDO
                ENDDO
              ENDIF
            elseIF ( Lump==1 .AND. Nvar==0 ) THEN
C--           Lumped scheme, with average K
              cb1 = 10.*area2*(cg(1) + cg(2) + cg(3) + iwet*3.*cmul)
              a(1,1) = cb1
              a(2,2) = cb1
              a(3,3) = cb1
              IF ( Its==2 ) THEN
                cb1 = 10.*area2
                DO i = 1 , 3
                  DO j = 1 , 3
                    da(i,j) = cb1*dp(i)*dc(j)
                  ENDDO
                ENDDO
              ENDIF
            elseIF ( Lump==0 .AND. Nvar==1 ) THEN
              cb1 = 1.5*area2
              a(1,1) = cb1*(6.*cg(1) + 2.*cg(2) + 2.*cg(3))
              a(1,2) = cb1*(2.*cg(1) + 2.*cg(2) + cg(3))
              a(1,3) = cb1*(2.*cg(1) + cg(2) + 2.*cg(3))
              a(2,2) = cb1*(2.*cg(1) + 6.*cg(2) + 2.*cg(3))
              a(2,3) = cb1*(cg(1) + 2.*cg(2) + 2.*cg(3))
              a(3,3) = cb1*(2.*cg(1) + 2.*cg(2) + 6.*cg(3))
              IF ( iwet==1 ) THEN
c	              CB2=7.5*AREA*CMUL
                cb2 = 7.5*area2*cmul           !corrected by Jim Yeh 4/15/2003
                a(1,1) = a(1,1) + 2.*cb2
                a(1,2) = a(1,2) + cb2
                a(1,3) = a(1,3) + cb2
                a(2,2) = a(2,2) + 2.*cb2
                a(2,3) = a(2,3) + cb2
                a(3,3) = a(3,3) + 2.*cb2
              ENDIF
              IF ( Its==2 ) THEN
                da(1,1) = cb1*(6.*dp(1) + 2.*dp(2) + 2.*dp(3))
                da(1,2) = cb1*(2.*dp(1) + 2.*dp(2) + dp(3))
                da(1,3) = cb1*(2.*dp(1) + dp(2) + 2.*dp(3))
                da(2,2) = cb1*(2.*dp(1) + 6.*dp(2) + 2.*dp(3))
                da(2,3) = cb1*(dp(1) + 2.*dp(2) + 2.*dp(3))
                da(3,3) = cb1*(2.*dp(1) + 2.*dp(2) + 6.*dp(3))
                da(2,1) = da(1,2)
                da(3,1) = da(1,3)
                da(3,2) = da(2,3)
                DO i = 1 , 3
                  DO j = 1 , 3
                    da(i,j) = da(i,j)*dc(j)
                  ENDDO
                ENDDO
              ENDIF
            elseIF ( Lump==0 .AND. Nvar==0 ) THEN
              cb1 = 2.5*area2*(cg(1) + cg(2) + cg(3))
              cb2 = cb1 + iwet*7.5*area2*cmul
              a(1,1) = 2.*cb2
              a(1,2) = cb2
              a(1,3) = cb2
              a(2,2) = 2.*cb2
              a(2,3) = cb2
              a(3,3) = 2.*cb2
              IF ( Its==2 ) THEN
                f(1) = cb1*(2.*dp(1) + dp(2) + dp(3))
                f(2) = cb1*(dp(1) + 2.*dp(2) + dp(3))
                f(3) = cb1*(dp(1) + dp(2) + 2.*dp(3))
                DO i = 1 , 3
                  DO j = 1 , 3
                    da(i,j) = f(i)*dc(j)      ! Notice that da is derived for the storage term of Netwon raphason matrix equation
                  ENDDO                       ! this f is not the gravity term.

                ENDDO
              ENDIF
            ENDIF
          ELSE
 
 
 
C--------------------------------RECTANGULAR ELEMENT-------------------------------------
 
C--         formulate the Bij matrix for rectangular element
c	          AREA=2.*AREA/DT
            area = area/Dt
            IF ( Lump==2 ) THEN
 
 
C             diagonallumping(finite difference)
              cb1 = 36.*area
              cb2 = iwet*36.*area*cmul
              IF ( Its==1 ) THEN             !Picard Iteration
              !###############################################################
              ! add by deqiang for the change of storage for Picared Iteration
              ! June 13,2008, Dr.Yeh didn't add this calculation
              ! Just follow the procedure of Newton-Raphson,
              ! Using Vol to store the reuslts
              !##############################################################
                cvol = 0.0
                a(1,1) = cb1*cg(1) + cb2
                a(2,2) = cb1*cg(2) + cb2
                a(3,3) = cb1*cg(3) + cb2
                a(4,4) = cb1*cg(4) + cb2
                wce = WCS(m) - WCR(m)
                DO i = 1 , 4
C----             check the pressure at the current time level, p.
                  IF ( P(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      !storenow = (SS(m)*P(ng(i)) + WCS(m))*P(ng(i))  ! Specific yield
                      storenow = WCS(m)*P(ng(i))  ! Simplified Specific yield
                    else
                      storenow = SS(m)*P(ng(i)) + WCS(m)!WCS(m)  !   by deiang
                    endif
                  ELSE                                  !june 12,2008
                    !unsaturated
                    storenow = SE(P(ng(i)),m)*wce + WCR(m)
                  ENDIF
C----             check the pressure at the previous time level, p1.
                  IF ( P1(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      !storeprev = (SS(m)*P1(ng(i)) + WCS(m))*P1(ng(i))  ! Specific yield
                      storeprev = WCS(m)*P1(ng(i))  ! Simplified Specific yield
                    else
                      storeprev = SS(m)*P1(ng(i)) + WCS(m)!WCS(m) !
                    endif
                  ELSE
                    !unsaturated
                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
                  ENDIF
                  
                  !change in storage at this node over a delt t
                  !mass balance only.
                  cstore = storenow - storeprev
                  cvol = cvol + cstore*Dt/4                !why divided by 4
                ENDDO
                ! for mass balance only
                rr = area*1.0
                IF ( Kfltyp==1 ) rr = area*xmul
                Vol = Vol + cvol*rr
                
              elseIF ( Its==2 ) THEN                !Newton-Raphson
c--------------modified by Jim Yeh 3/20/03 for mixed Richards' equation
                cvol = 0.0
                wce = WCS(m) - WCR(m)
                DO i = 1 , 4
C----             check the pressure at the current time level, p.
                  IF ( P(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storenow = (SS(m)*P(ng(i)) + WCS(m))*P(ng(i))
                    else
                      storenow = SS(m)*P(ng(i)) + WCS(m)  !WCR(m)
                    endif
                  ELSE
                    !unsaturated
                    storenow = SE(P(ng(i)),m)*wce + WCR(m)                            
                  ENDIF
C----             check the pressure at the previous time level, P1.
                  IF ( P1(ng(i))>=0. ) THEN
                    !saturated
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storeprev = (SS(m)*P1(ng(i)) + WCS(m))*P1(ng(i))
                    else
                      storeprev = SS(m)*P1(ng(i)) + WCS(m) !WCR(m)
                    endif
                  ELSE
                    !unsaturated
                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
                  ENDIF
                  
                  ! cstore: change in storage at this node over a delt t
                  cstore = storenow - storeprev
                  a(i,i) = cb1*cstore
                  
                  !mass balance only.
                  cvol = cvol + cstore*Dt/4    !why divided by 4
                ENDDO
                rr = area*1.0
                IF ( Kfltyp==1 ) rr = area*xmul
                Vol = Vol + cvol*rr
C--             compute the derivative of Bij wrt psi at each node of
C               the element
                DO i = 1 , 4
                    !Notice that da is derived for the storage term of Netwon raphason matrix equation
                    !da(i,i) = cb1*((cg(i))+iwet*ss(m))  ! Modified by yu-li 2017.10.24 
                    da(i,i) = cb1*((cg(i))+iwet*cmul)   ! Modified by yu-li 2017.10.24
                    !cg = dtheta/dpsi,
		                !add ss(m)to stablize the solution for unsat flow
		                !ss(m) is not a stabilizer, it is needed for saturated flow 
		                !when using mixed Richards' equation.
		                !comment by Deqiang July 16,2008
                ENDDO
              ENDIF
c---------------------------end of modification------------------------------------
            ENDIF
c           End of diagonal lumping (FD)
 
 
 
C-----Finite element lumping with linear variation
            IF ( Lump==1 .AND. Nvar==1 ) THEN   !finite element lumping
	             !with linear variation
              cb1 = 4.*area
              cb2 = iwet*36.*area*cmul
              a(1,1) = cb1*(4.*cg(1) + 2.*cg(2) + cg(3) + 2.*cg(4))
     &                 + cb2
              a(2,2) = cb1*(2.*cg(1) + 4.*cg(2) + 2.*cg(3) + cg(4))
     &                 + cb2
              a(3,3) = cb1*(cg(1) + 2.*cg(2) + 4.*cg(3) + 2.*cg(4))
     &                 + cb2
              a(4,4) = cb1*(2.*cg(1) + cg(2) + 2.*cg(3) + 4.*cg(4))
     &                 + cb2
              IF ( Its==2 ) THEN
                cb2 = 2.*cb1
                cb4 = 4.*cb1
                da(1,1) = cb4*dc(1)*dp(1)
                da(1,2) = cb2*dc(2)*dp(1)
                da(1,3) = cb1*dc(3)*dp(1)
                da(1,4) = cb2*dc(4)*dp(1)
                da(2,1) = cb2*dc(1)*dp(2)
                da(2,2) = cb4*dc(2)*dp(2)
                da(2,3) = cb2*dc(3)*dp(2)
                da(2,4) = cb1*dc(4)*dp(2)
                da(3,1) = cb1*dc(1)*dp(3)
                da(3,2) = cb2*dc(2)*dp(3)
                da(3,3) = cb4*dc(3)*dp(3)
                da(3,4) = cb2*dc(4)*dp(3)
                da(4,1) = cb2*dc(1)*dp(4)
                da(4,2) = cb1*dc(2)*dp(4)
                da(4,3) = cb2*dc(3)*dp(4)
                da(4,4) = cb4*dc(4)*dp(4)
              ENDIF
                                            !End of FE lumping with linear
            elseIF ( Lump==1 .AND. Nvar==0 ) THEN
                                          !finite element lumping
	             !with constant variation
              cb1 = 9.*area*(cg(1) + cg(2) + cg(3) + cg(4)
     &              + iwet*4.*cmul)
              a(1,1) = cb1
              a(2,2) = cb1
              a(3,3) = cb1
              a(4,4) = cb1
              IF ( Its==2 ) THEN
                cb1 = 9.*area
                DO i = 1 , 4
                  DO j = 1 , 4
                    da(i,j) = cb1*dc(j)*dp(i)
                  ENDDO
                ENDDO
              ENDIF
                                       !End of FE lumping with constant V
            elseIF ( Lump==0 .AND. Nvar==1 ) THEN
                                          !consistent scheme-linear variation
              a(1,1) = area*(9.*cg(1) + 3.*cg(2) + cg(3) + 3.*cg(4))
              a(1,2) = area*(3.*cg(1) + 3.*cg(2) + cg(3) + cg(4))
              a(1,3) = area*(cg(1) + cg(2) + cg(3) + cg(4))
              a(1,4) = area*(3.*cg(1) + cg(2) + cg(3) + 3.*cg(4))
              a(2,2) = area*(3.*cg(1) + 9.*cg(2) + 3.*cg(3) + cg(4))
              a(2,3) = area*(cg(1) + 3.*cg(2) + 3.*cg(3) + cg(4))
              a(2,4) = a(1,3)
              a(3,3) = area*(cg(1) + 3.*cg(2) + 9.*cg(3) + 3.*cg(4))
              a(3,4) = area*(cg(1) + cg(2) + 3.*cg(3) + 3.*cg(4))
              a(4,4) = area*(3.*cg(1) + cg(2) + 3.*cg(3) + 9.*cg(4))
              IF ( iwet==1 ) THEN
                cb1 = 4.*area*cmul
                cb2 = 2.*cb1
                cb4 = 4.*cb1
                a(1,1) = a(1,1) + cb4
                a(1,2) = a(1,2) + cb2
                a(1,3) = a(1,3) + cb1
                a(1,4) = a(1,4) + cb2
                a(2,2) = a(2,2) + cb4
                a(2,3) = a(2,3) + cb2
                a(2,4) = a(2,4) + cb1
                a(3,3) = a(3,3) + cb4
                a(3,4) = a(3,4) + cb2
                a(4,4) = a(4,4) + cb4
              ENDIF
              IF ( Its==2 ) THEN         !Newton-Raphson
                da(1,1) = area*(9.*dp(1) + 3.*dp(2) + dp(3) + 3.*dp(4))
                da(1,2) = area*(3.*dp(1) + 3.*dp(2) + dp(3) + dp(4))
                da(1,3) = area*(dp(1) + dp(2) + dp(3) + dp(4))
                da(1,4) = area*(3.*dp(1) + dp(2) + dp(3) + 3.*dp(4))
                da(2,1) = da(1,2)
                da(2,2) = area*(3.*dp(1) + 9.*dp(2) + 3.*dp(3) + dp(4))
                da(2,3) = area*(dp(1) + 3.*dp(2) + 3.*dp(3) + dp(4))
                da(2,4) = da(1,3)
                da(3,1) = da(1,3)
                da(3,2) = da(2,3)
                da(3,3) = area*(dp(1) + 3.*dp(2) + 9.*dp(3) + 3.*dp(4))
                da(3,4) = area*(dp(1) + dp(2) + 3.*dp(3) + 3.*dp(4))
                da(4,1) = da(1,4)
                da(4,2) = da(2,4)
                da(4,3) = da(3,4)
                da(4,4) = area*(3.*dp(1) + dp(2) + 3.*dp(3) + 9.*dp(4))
                DO i = 1 , 4
                  DO j = 1 , 4
                    da(i,j) = da(i,j)*dc(j)
                  ENDDO
                ENDDO
              ENDIF
                                       !End of FE consistent-linear weights
            elseIF ( Lump==0 .AND. Nvar==0 ) THEN
                                          !consistent scheme-constant weights
              cb1 = 4.*area*(cg(1) + cg(2) + cg(3) + cg(4)
     &              + iwet*4.*cmul)
              cb2 = 2.*cb1
              cb4 = 4.*cb1
              a(1,1) = cb4
              a(1,2) = cb2
              a(1,3) = cb1
              a(1,4) = cb2
              a(2,2) = cb4
              a(2,3) = cb2
              a(2,4) = cb1
              a(3,3) = cb4
              a(3,4) = cb2
              a(4,4) = cb4
              IF ( Its==2 ) THEN         !for newton-raphson
                f(1) = area*(4.*dp(1) + 2.*dp(2) + dp(3) + 2.*dp(4))
                f(2) = area*(2.*dp(1) + 4.*dp(2) + 2.*dp(3) + dp(4))
                f(3) = area*(dp(1) + 2.*dp(2) + 4.*dp(3) + 2.*dp(4))
                f(4) = area*(2.*dp(1) + dp(2) + 2.*dp(3) + 4.*dp(4))
                DO i = 1 , 4
                  DO j = 1 , 4
                    da(i,j) = f(i)*dc(j)
                  ENDDO
                ENDDO
              ENDIF
            ENDIF                        !End of consistent scheme-constent weights
 
          ENDIF
C----------------------------end of retangular elements------------------------
 
 
          DO i = 2 , nus
            DO j = 1 , i - 1
              a(i,j) = a(j,i)
            ENDDO
          ENDDO
 
C--       construct element matrices
 
          IF ( Its==1 ) THEN          !picard iteration {Second step for the derivation of picard matrix equation.}
            DO i = 1 , nus
              DO j = 1 , nus
                er(i) = er(i) - a(i,j)*xmul*P1(ng(j))
                el(i,j) = el(i,j) + xmul*a(i,j)
              ENDDO
            ENDDO
          ELSE                          !Newton-Raphson (mixed form) {Second step for the derivation of Netwon-Raphason matrix equatio }
            DO i = 1 , nus
			if(lump==2) then     !mixed Richard form by Dr.Yeh
                  er(i) = er(i) + xmul*a(i,i)
                                        !add xmul 11/16/03 (for axisymmetrical)
                  el(i,i) = el(i,i) + xmul*da(i,i)
			else
				do j=1,nus
				er(I)=er(I)+A(I,J)*XMUL*DP(J)
				el(I,J)=el(I,J)+XMUL*(A(I,J)+DA(I,J))
				enddo
			endif
            ENDDO
          ENDIF
        ENDIF
C----------------------------------------------------------------------------
C       End of Construction of the element matrix for transient flow
C----------------------------------------------------------------------------
 
 
C--     assemble the element matrix into global matrix
 
         DO i = 1 , nus
          in = ng(i)
          DO j = 1 , nus
            jn = ng(j)
            DO k = 1 , Nt(in)
              IF ( Nc(in,k)==jn ) THEN
                Gl(in,k) = Gl(in,k) + el(i,j)
                                        !GL left-hand side  global matrix
                GOTO 20                 !GR Right-hand side global matrix
              ENDIF
            ENDDO
 20       ENDDO
          Gr(in) = Gr(in) - er(i)
        ENDDO
 
      ENDDO
 
C--------------End of Element loop------------------------------------------

!!!=========================================================================!!!
!!! This add source and sink term to the globle matrix is for source/sink   !!! 
!!! located at the center of the element.                                   !!!
!!!                                                                         !!!
!!! Copied from DeqiangMao's backup code by yu-li at 2015.08.16.            !!!
!!!=========================================================================!!!
!!!      IF ( Ids>0 ) THEN   !If source or sink terms are involved.
!!!        DO i = 1 , Ns       !number of sources or sinks
!!!          n = Nels(i)       ! n: Element number
!!!          nus = 4
!!!          qmult = 36.         !144/4  uniformly distribute the source
!!!          IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) THEN
!!!            nus = 3
!!!            qmult = 60.       !180/3  uniformly distribute the source
!!!          ENDIF
!!!                    !DO j = 1 , nus
!!!                        !nods = Nodmat(n,j)
!!!                        !Gr(nods) = Gr(nods) + Qs(i)*qmult
!!!                                       !add sink or source to the node
!!!                    !ENDDO
!!!        ENDDO
!!!      ENDIF
!!!
!!!=========================================================================!!!
!!! This add source and sink term to the globle matrix is for source/sink   !!! 
!!! located at the node.                                                    !!!
!!!                                                                         !!!
!!! Copied from DeqiangMao's backup code and modified by yu-li at 2015.08.16.!!
!!!                                                                         !!!
!!! relation about different winnls.doc                                     !!!
!!! Winnls for GUI_pumpingnode                                              !!!
!!! Change the pumping location from center of element to node.             !!!
!!! Make these changes for Shaoyang, Taiwan. August 20, 2010                !!!
!!! They only change is in subroutine MATRIX. And MATRIXS                   !!!
!!! Both change the source from element center to node.                     !!!
!!!=========================================================================!!!
      IF ( Ids>0 ) THEN   !If source or sink terms are involved.
        DO i = 1 , Ns       !number of sources or sinks
          n = Nels(i)     ! n: Node number
          nus = 4
          qmult =144 !36. change for node         !144/4  uniformly distribute the source
          
          ! For pure triangle elements, not sure how to deal with the mixed element. yu-li
          !nus = 3
          !qmult = 180 !60. yu-li changes 60 to 180  !180/3  uniformly distribute the source
          
!yu-li          ! If we add source/sink at the boundary node, bug may occurs here since
!yu-li          ! (1) total node number will be larger than total element number.
!yu-li          ! (2) we use upper right element to check for nus = 3 or 4.
!yu-li          IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) THEN
!yu-li            nus = 3
!yu-li            qmult = 180 !60. yu-li changes 60 to 180  !180/3  uniformly distribute the source
!yu-li          ENDIF
          !DO j = 1 , nus
            !nods = Nodmat(n,j)
            !Gr(nods) = Gr(nods) + Qs(i)*qmult*nus !qmult!JSC! change 144.0 to qmult*nus
                                    
            ! Here may has problem since we use upper right element 
            ! to check for nus = 3 or 4. So the node may belongs to rectangle and 
            ! triangle element at the same time. !!! Need to be check. !!!
             Gr(n) = Gr(n) + Qs(i)*qmult   !add sink or source to the node         
          !ENDDO
        ENDDO
      ENDIF
      
C---- If the solution converges, calculate qin, qout, qtot
 
      IF ( Iconv==1 ) THEN

      
        DO i = 1 , Nnode
        ! here, we don't need do the operation 
        ! sum = sum + Gl(i,j)*P(nj
        ! using the vector flux(i), we already can calculate
        ! qin,qout,qtot.
        ! Another problem is that Gl(i,j) is already multiply
        ! by the coefficient 144 or 180. Even if we want to calculate
        ! the flux, it's need to be divided by the coefficient.
        ! therefore, comment these sentenses.
        ! comment by Deqiang July 16,2008        
!c         CR(I)=CR(I)+FLUX(I)
!          sum = 0.
!          DO j = 1 , Nt(i)
!            nj = Nc(i,j)
!            sum = sum + Gl(i,j)*P(nj)     !left=hand side for Picard
!          ENDDO
!          IF ( Kode(i)>0 ) THEN             !if this node is a prescribed head
!c	    else
!c	    if(flux(i).eq.0.) flux(i)=-Gr(i) !flux at each node in
!C     Netwon-Raphson
!            IF ( Its==1 ) flux(i) = sum - Gr(i) !flux at each node in Picard
!          ENDIF
 
C         IF(ICONV.EQ.1) THEN  !if the solution converges, check qin
c         and qout. CR(I)=P(I)-P1(I)
          Qtot = Qtot + flux(i)*Dt
          IF ( flux(i)>0.0 ) THEN
            Qin = Qin + flux(i)*Dt
          ELSE
            Qout = Qout + flux(i)*Dt
          ENDIF
C         ENDIF
        ENDDO
 
        IF ( Ids>0 ) THEN  !If source/sink exist, add the flow from source/sink
          DO i = 1 , Ns
            IF ( Qs(i)>0 ) THEN
              Qin = Qin + Qs(i)*Dt
            ELSE
              Qout = Qout + Qs(i)*Dt
            ENDIF
            Qtot = Qtot + Qs(i)*Dt
          ENDDO
        ENDIF
 
      ENDIF
 
      END SUBROUTINE MATRIX

      
!*==influx.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004

C***********************************************************************
C-- This subroutine computes the flux at all nodes and also the
C   influx at the boundary nodes
C***********************************************************************
 
      SUBROUTINE INFLUX(An,Aq,Bq1,Bq2,Cang,Dec,Eps,Kfltyp,Kode,Loc,
     &                  Mband,Nc,Nd,Nelem,Nnode,Nodmat,Nt,P,Pvc,Q,Qvc,
     &                  Q1,Q2,Rvc,Sang,Svc,X,Xvc,Y,printmessage,
     &                  unconfined)
      use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
!*--********************************************************************
!A INPUT  - AN
!A OUTPUT - AQ
!A OUTPUT - BQ1
!A OUTPUT - BQ2
!A INPUT  - CANG
!A PASSED - DEC
!A PASSED - EPS
!A INPUT  - KFLTYP
!A INPUT  - KODE
!A PASSED - LOC
!A INPUT  - MBAND
!A INPUT  - NC
!A PASSED - ND
!A INPUT  - NELEM
!A INPUT  - NNODE
!A INPUT  - NODMAT
!A INPUT  - NT
!A INPUT  - P
!A PASSED - PVC
!A OUTPUT - Q
!A PASSED - QVC
!A OUTPUT - Q1
!A OUTPUT - Q2
!A PASSED - RVC
!A INPUT  - SANG
!A PASSED - SVC
!A INPUT  - X
!A PASSED - XVC
!A INPUT  - Y
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ILUCG    XK
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  /MAT/    SATK
! local vars  AREA     AREA2    BI       CA       CB       CB1
!             CB2      CC       CC1      CC2      CI       COND11
!             COND21   COND22   COS2     E1       E2       EAQ
!             EB1      EB2      I        IN       J        K        M
!             N        NG       NUS      PI2      PK1      PK2
!             SIN2     W1       W2       XK11     XK21     XK22
!             XMUL
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      REAL*8 An , area , area2 ,
     &     bi ,  ca , Cang , cb , cb1 , cb2 ,
     &     cc , cc1 , cc2
      REAL*8 ci , cond11 , cond21 , cond22 , cos2 ,  
     &     e1 , e2 , eaq , eb1 , eb2 , Eps , P , pi2 , pk1 , pk2 , 
     &     Q
      REAL*8 Q1,Q2,Sang ,sin2, w1,w2 ,X , XK , xk11 , xk21 ,xk22,xmul, Y
      INTEGER i , in , j , k , Kfltyp , Kode , Loc , m , Mband ,
     &        n , Nc , Nd , Nelem , ng , Nnode , Nodmat ,  Nt , nus
C*** End of declarations inserted by SPAG
      
     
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
      
      
      pi2 = 2.*3.14159            !axisymmetrical flow JY 11/16/03
      !DO i = 1 , Nnode
      !  !Q1(i) = 0.
      !  !Q2(i) = 0.
      !  Bq1(i) = 0.
      !  Bq2(i) = 0.
      !ENDDO
      !DO j = 1 , Mband
      !  DO i = 1 , Nnode
      !    Aq(i,j) = 0.
      !  ENDDO
      !ENDDO
      Aq(:,:)=0
      Bq1(:)=0
      Bq2(:)=0
      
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
          !eb1(i) = 0.
          !eb2(i) = 0.
        ENDDO
        !DO j = 1 , nus
        !  DO i = 1 , nus
        !    eaq(i,j) = 0.
        !  ENDDO
        !ENDDO
        eb1(:)=0
        eb2(:)=0
        eaq(:,:)=0
        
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
                pk1 = SATK(1,m) * p(i) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * p(i) ! Hydraulic Transmissivity
            else
                pk1 = SATK(1,m)
                pk2 = SATK(2,m)
            endif
          ELSE
C--         if the node is unsaturated
            pk1 = XK(P(i),m,1)
            pk2 = XK(P(i),m,2)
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
      END SUBROUTINE INFLUX
!*==mainsb.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C***********************************************************************
      SUBROUTINE INFLUX2(An,Aq,Bq1,Bq2,Cang,Dec,Eps,Kfltyp,Kode,Loc,
     &                  Mband,Nc,Nd,Nelem,Nnode,Nodmat,Nt,P,Pvc,Q,Qvc,
     &                  Q1,Q2,Rvc,Sang,Svc,X,Xvc,Y,printmessage,
     &                  unconfined)
C***********************************************************************
C-- This subroutine computes the gradient at all nodes and also the
C   gradient at the boundary nodes
C***********************************************************************
      !use material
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
C*** End of declarations inserted by SPAG
      
     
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
          i = ng(k)
C--       determine the principal unsaturated conductivity PK11, and
C         PK22
          IF ( P(i)>=0. ) THEN
C--         if this node is saturated
            !pk1 = SATK(1,m)
            !pk2 = SATK(2,m)
            
            !! Yu-Li 2017.10.20
            !! If the domain is horizontal and the aquifer is unconfined.
            !! Hydraulic Transmissivity is the depth average from 
            !! the water table to the bottom of well screen.
            !if(Kfltyp==0 .and. unconfined==1) then
            !    pk1 = SATK(1,m) * pg(k) ! Hydraulic Transmissivity
            !    pk2 = SATK(2,m) * pg(k) ! Hydraulic Transmissivity
            !endif
            
            pk1 = 1
            pk2 = 1
          ELSE
C--         if the node is unsaturated
            !pk1 = XK(P(i),m,1)
            !pk2 = XK(P(i),m,2)
            pk1 = 1
            pk2 = 1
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
        IF ( Kode(i)>=1 .OR. Kode(i)== - 1 ) Q(i) = -Q1(i)*COS(An(i))
     &       - Q2(i)*SIN(An(i))
      ! Kode = 0: inside node or prescribed flux boundary.
      !      = 1: prescribed head boundary.
      !      = 2: prescribed seepage face with initial pressure/total head boundary.
      !      = -2: prescribed seepage face with initial flux boundary.
      !      = -1: unit gradient boundary.
      ENDDO
      END SUBROUTINE INFLUX2
      
      SUBROUTINE INFLUX3(An,Aq,Bq1,Bq2,Cang,Dec,Eps,Kfltyp,Kode,Loc,
     &                  Mband,Nc,Nd,Nelem,Nnode,Nodmat,Nt,P,Pvc,Q,Qvc,
     &                  Q1,Q2,Rvc,Sang,Svc,X,Xvc,Y,printmessage,
     &                  unconfined)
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
      
      
      pi2 = 2.*3.14159            !axisymmetrical flow JY 11/16/03
      DO i = 1 , Nnode
        !Q1(i) = 0.
        !Q2(i) = 0.
        Bq1(i) = 0.
        Bq2(i) = 0.
      ENDDO
        
      do i=1,nnode
          
      enddo
      
      
      

      DO i = 1 , Nnode
        Q1(i) = Bq1(i)
        Q2(i) = Bq2(i)
      ENDDO
      END SUBROUTINE
!*==conect.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
C***********************************************************************
C-- this subroutine creates nodal connections from element connectivity
C***********************************************************************
 
      SUBROUTINE CONECT(Ice,Mb,Nc,Nd,Nel,Nn,Node,Nodel,Nt)
      IMPLICIT NONE

      INTEGER i , i1 , i2 , Ice , ie , in , j , k , l , m , Mb , min ,
     &        n1 , n2 , Nc , Nd , Nel , Nn , Node , Nodel
      INTEGER Nt , nus  !,tem  !JSC,
      REAL*8 Pre
C*** End of declarations inserted by SPAG
      DIMENSION Ice(Nn) , Nc(Nn,Mb) , Nd(Nn) , Node(Nel,5) ,
     &          Nodel(Nn,32) , Nt(Nn) , Pre(Nn)!,tem(Nn) !JSC,
      
      nc(:,:)=0
      
      DO i = 1 , Nn
        Ice(i) = 0
        Nt(i) = 1
        Nc(i,1) = i
        DO j = 1 , 32
          Nodel(i,j) = 0
        ENDDO
      ENDDO


      DO i = 1 , Nel
C--     determine if it is a triangular element or rectangular
       nus = 4                                                !JSC, MOVE THIS TO THE DO CIRCLE
      IF ( Node(i,3)==Node(i,4) .OR. Node(i,4)==0 ) nus = 3   !JSC, MOVE THIS TO THE DO CIRCLE
        DO i1 = 1 , nus
          n1 = Node(i,i1)
          Ice(n1) = Ice(n1) + 1 ! accmulate the numbers of the sourrding nodes
          Nodel(n1,Ice(n1)) = i ! save the elem number for the Node n1
          DO i2 = 1 , nus
            IF ( i1/=i2 ) THEN
              n2 = Node(i,i2) ! identify the number of the other 2 nodes
              DO j = 1 , Nt(n1)
                IF ( Nc(n1,j)==n2 ) GOTO 20
              ENDDO
              Nt(n1) = Nt(n1) + 1
              Nc(n1,Nt(n1)) = n2  ! save the neighber node number
            ENDIF
 20       ENDDO
        ENDDO
      ENDDO
      DO i = 1 , Nn
        IF ( Nt(i)/=1 ) THEN
          DO j = 1 , Nt(i) - 1
            DO k = j + 1 , Nt(i)
              IF ( Nc(i,k)<Nc(i,j) ) THEN
                min = Nc(i,k)
                Nc(i,k) = Nc(i,j)
                Nc(i,j) = min
              ENDIF
            ENDDO
          ENDDO
        ENDIF
      ENDDO
      DO i = 1 , Nn
        DO j = 1 , Nt(i)
          IF ( Nc(i,j)==i ) THEN
            Nd(i) = j
            GOTO 100
          ENDIF
        ENDDO
 100  ENDDO
      
      ! yuli deleted. 2020.04.22
!      DO i = 1 , Nn
!        Pre(i) = Ice(i)
!        DO j = 1 , Pre(i)
!          ie = Nodel(i,j) ! element number
!          nus = 4                                                           !JSC,  ADD IT, design for slop simulation 
!          IF ( Node(ie,3)==Node(ie,4) .OR. Node(ie,4)==0 ) nus = 3          !JSC,  add it. combine triangle and rectangle
!
!          DO k = 1 , nus
!            in = Node(ie,k)
!            DO l = 1 , Pre(in)
!              DO m = 1 , Ice(i)
!                IF ( Nodel(in,l)==Nodel(i,m) ) GOTO 120
!              ENDDO
!              Ice(i) = Ice(i) + 1
!              Nodel(i,Ice(i)) = Nodel(in,l)
!            ENDDO
! 120      ENDDO
!        ENDDO
!      ENDDO
      END SUBROUTINE CONECT
C***********************************************************************
C-- this subroutine computes and writes the moisture profile
C***********************************************************************
 
      SUBROUTINE MOIST(Ne,Nn,Nodmat,P,T,T1)
	use material
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - NE
!A INPUT  - NN
!A INPUT  - NODMAT
!A INPUT  - P
!A OUTPUT - T
!A OUTPUT - T1
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       SE
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  /MAT/    POR      WCR      WCS
! local vars  I        J        M        N        NUS      PAV
! uses PARAMs NSL
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      REAL*8 P , pav ,  SE , T , T1 
      INTEGER i ,  j , m , n , Ne , Nn , Nodmat ,  nus
C*** End of declarations inserted by SPAG
 
      DIMENSION Nodmat(Ne,5) , P(Nn) , T(Ne) , T1(Nn)
	
      DO n = 1 , Ne
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
        nus = 4                                                      !JSC put this into the do circle
        IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3     !JSC put this into the do circle
        pav = 0
        
        ! Moisture on the node
        DO j = 1 , nus
          i = Nodmat(n,j)
          pav = pav + P(i)/nus
          IF ( P(i)<0. ) THEN
            T1(i) = (WCS(m) - WCR(m))*SE(P(i),m) + WCR(m)
          ELSE
            !T1(i) = POR(m)
            T1(i) = WCS(m)
          ENDIF
        ENDDO
        
        ! Moisture on the element
        IF ( pav<0. ) THEN
          T(n) = (WCS(m) - WCR(m))*SE(pav,m) + WCR(m)
        ELSE
          !T(n) = POR(m)
          T(n) = WCS(m)
        ENDIF
      ENDDO
      END SUBROUTINE MOIST
!*==move.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- Subroutine to move the particles backward
C***********************************************************************