C***********************************************************************
C-- this subroutine forms the element matrices and assembles them
C-- consistent or lumped scheme can be used to evaluate B matrix
C***********************************************************************
 

      SUBROUTINE MATRIX_f(Cang,Gl,Dt,Gr,Its,Kfltyp,Kode,Kstdy,Lump,
     &                  Mband,Nc,Nelem,Nnode,Nodmat,Nt,Nvar,pms
     &                  ,P1,Q,Sang,X,Y,time,locfdata,unconfined)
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
      
      
	pi2 = 2.*3.14159
	
	lump=1
	nvar=0
      Its=1
!      vol=0
	 !axisymmetrical flow JY 11/16/03
      DO i = 1 , Nnode
       
        Gr(i) = 0.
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
          er(i) = 0.
  !        f(i) = 0.
          DO j = 1 , nus
            el(i,j) = 0.
          ENDDO
        ENDDO

C--     determine unsaturated variables for corner nodes
        iwet = 0            !saturation switch 1=saturated, 0= unsaturated
        sin2 = Sang(n)*Sang(n)
        cos2 = Cang(n)*Cang(n)
 
        DO k = 1 , nus
          i = ng(k)
          pg(k) = Pms(i)
C--       determine the principal unsaturated conductivity PK11, and
C--       PK22 and the moisture capacity term CG(K)
          IF ( pg(k)>=0. ) THEN
            ! Saturated
            cg(k) = 0.
            iwet = 1
            
            ! Yu-Li 2017.10.20
            ! If the domain is horizontal and the aquifer is unconfined.
            ! Hydraulic Transmissivity is the depth average from 
            ! the water table to the bottom of well screen.
            if(Kfltyp==0 .and. unconfined==1) then
                pk1 = SATK(1,m) * pg(k) ! Hydraulic Transmissivity
                pk2 = SATK(2,m) * pg(k) ! Hydraulic Transmissivity
            else
                pk1 = SATK(1,m)
                pk2 = SATK(2,m)
            endif
          ELSE
C--         if the node is unsaturated
            ! Yu-Li 2017.10.20
            ! No need to modify for the horizontal unconfined aquifer.
            ! This is because moisture capacity curve C(h) is the depth average from 
            ! the ground surface to the bottom of well screen.
            pk1 = XK(pg(k),m,1)
            pk2 = XK(pg(k),m,2)
            cg(k) = XCM(pg(k),m)
          ENDIF
 
C--       determine conductivity tensor
          xk11(k) = pk1*cos2 + pk2*sin2
          xk22(k) = pk1*sin2 + pk2*cos2
          xk21(k) = (pk1 - pk2)*Sang(n)*Cang(n)

        ENDDO
      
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
          cmul = SS(m)
        endif
      
 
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
      ! Storage change term
	if(time.EQ.0) THEN
         do j=1,nus
            if(pms(ng(j)).gt.0.)then
               !tmp=SS(m) ! Modified by yu-li 2017.10.24
               tmp=cmul   ! Modified by yu-li 2017.10.24
            else
               tmp=0.
            endif
                          ! C(h)+Ss
            AG(j)=q(ng(j))*(xcm(pms(ng(j)),m)+tmp)
         enddo 
	   CB1=4.*AREA                                      
				
		 A(1,1)=CB1*(4.*AG(1)+2.*AG(2)+AG(3)+2.*AG(4))
		 A(2,2)=CB1*(2.*AG(1)+4.*AG(2)+2.*AG(3)+AG(4))
		 A(3,3)=CB1*(AG(1)+2.*AG(2)+4.*AG(3)+2.*AG(4))
		 A(4,4)=CB1*(2.*AG(1)+AG(2)+2.*AG(3)+4.*AG(4))
       
		 do j=1,nus
           Gr(ng(j))=Gr(ng(j))+a(j,j)
         enddo  
	endif
!---------------------------------------------------------------------------------

        IF ( Kstdy/=1 ) THEN     !if steady flow jump over to 1
 
 
        ! Storage change term
C------------------------------------------------------------------------
C         Transient flow
C------------------------------------------------------------------------
C--       initialize B and DB matrices
          DO j = 1 , nus
            DO i = 1 , nus
              a(i,j) = 0.
   !           da(i,j) = 0.
            ENDDO
          ENDDO
 
 
C--------------------------------TRIANGULAR ELEMENT------------------------
 
C--       formulate the Bij matrix for triangular element (stored in A)
          IF ( nus==3 ) THEN
c	      
            area2 = area2/Dt ! added by yuli 2016.02.21 by comparing with subroutine matrix()
            
            IF ( Lump==1 .AND. Nvar==1 ) THEN
C--           Lumped scheme, with linear K
              cb1 = 7.5*area2
              cb2 = iwet*30.*area2*cmul
              a(1,1) = cb1*(2.*cg(1) + cg(2) + cg(3)) + cb2
              a(2,2) = cb1*(cg(1) + 2.*cg(2) + cg(3)) + cb2
              a(3,3) = cb1*(cg(1) + cg(2) + 2.*cg(3)) + cb2
              
            elseIF ( Lump==1 .AND. Nvar==0 ) THEN
C--           Lumped scheme, with average K
              cb1 = 10.*area2*(cg(1) + cg(2) + cg(3) + iwet*3.*cmul)
              a(1,1) = cb1
              a(2,2) = cb1
              a(3,3) = cb1
              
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
            elseIF ( Lump==0 .AND. Nvar==0 ) THEN
              cb1 = 2.5*area2*(cg(1) + cg(2) + cg(3))
              cb2 = cb1 + iwet*7.5*area2*cmul
              a(1,1) = 2.*cb2
              a(1,2) = cb2
              a(1,3) = cb2
              a(2,2) = 2.*cb2
              a(2,3) = cb2
              a(3,3) = 2.*cb2
            ENDIF
          ELSE
 
C--------------------------------RECTANGULAR ELEMENT-------------------------------------
 
C--         formulate the Bij matrix for rectangular element
	          AREA=AREA/DT
!            area = 2*area/Dt
 !               diagonallumping(finite difference)
              
              IF ( lump==2 .and. Its==1 ) THEN             !Picard Iteration
              ! added by yuli start 2016.02.21 by comparing with subroutine matrix()
              !###############################################################
              ! add by deqiang for the change of storage for Picared Iteration
              ! June 13,2008, Dr.Yeh didn't add this calculation
              ! Just follow the procedure of Newton-Raphson,
              ! Using Vol to store the reuslts
              !##############################################################
              ! added by yuli end 2016.02.21 by comparing with subroutine matrix()
                cb1 = 36.*area
                cb2 = iwet*36.*area*cmul
                
!                cvol = 0.0 ! added by yuli 2016.02.21 by comparing with subroutine matrix()
                a(1,1) = cb1*cg(1) + cb2
                a(2,2) = cb1*cg(2) + cb2
                a(3,3) = cb1*cg(3) + cb2
                a(4,4) = cb1*cg(4) + cb2
!                wce = WCS(m) - WCR(m)
!                DO i = 1 , 4
!C----             check the pressure at the current time level, p.
!                  IF ( PMS(ng(i))>=0. ) THEN             !saturated
!                    
!                    
!                    ! Yu-Li 2017.10.20
!                    ! If the domain is horizontal and the aquifer is unconfined.
!                    ! Aquifer thickness is changing with time.
!                    if(Kfltyp==0 .and. unconfined==1) then
!                      storenow = (SS(m)*Pms(ng(i)) + WCS(m))*Pms(ng(i))
!                    else
!                      storenow = SS(m)*Pms(ng(i)) + WCS(m)!WCS(m)  !   by deiang ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                    endif
!                  ELSE                                  !june 12,2008
!                    storenow = SE(Pms(ng(i)),m)*wce + WCR(m)
!                                                  !unsaturated
!                  ENDIF
!C----             check the pressure at the previous time level, p1.
!                  IF ( P1(ng(i))>=0. ) THEN                !saturated
!                    storeprev = SS(m)*P1(ng(i)) + WCS(m)!WCS(m) ! ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                    
!                    ! Yu-Li 2017.10.20
!                    ! If the domain is horizontal and the aquifer is unconfined.
!                    ! Aquifer thickness is changing with time.
!                    if(Kfltyp==0 .and. unconfined==1) then
!                      storeprev = (SS(m)*P1(ng(i)) + WCS(m))*P1(ng(i))
!                    endif
!                  ELSE
!                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
!                                                  !unsaturated
!                  ENDIF
!                  cstore = storenow - storeprev
!                                         !change in storage at this node over a delt t
!                  cvol = cvol + cstore*Dt/4                  ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                                         !mass balance only. ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                ENDDO
!                ! for mass balance only         ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                rr = area*1.0                   ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                IF ( Kfltyp==1 ) rr = area*xmul ! added by yuli 2016.02.21 by comparing with subroutine matrix()
!                Vol = Vol + cvol*rr             ! added by yuli 2016.02.21 by comparing with subroutine matrix()
	
              elseIF ( lump==2 .and. Its==2 ) THEN                !Newton-Raphson
                cb1 = 36.*area
                cb2 = iwet*36.*area*cmul
c--------------modified by Jim Yeh 3/20/03 for mixed Richards' equation
!                cvol = 0.0
                wce = WCS(m) - WCR(m)
                DO i = 1 , 4
C----             check the pressure at the current time level, p.
                  IF ( PMS(ng(i))>=0. ) THEN
                    !saturated 
                    ! Yu-Li 2017.10.20
                    ! If the domain is horizontal and the aquifer is unconfined.
                    ! Aquifer thickness is changing with time.
                    if(Kfltyp==0 .and. unconfined==1) then
                      storenow = (SS(m)*Pms(ng(i)) + WCS(m))*Pms(ng(i))
                    else
                      ! added by yuli 2016.02.21 by comparing with subroutine matrix()
                      storenow = SS(m)*Pms(ng(i)) + WCS(m)  !WCR(m)
                    endif
                  ELSE
                    !unsaturated
                    storenow = SE(Pms(ng(i)),m)*wce + WCR(m)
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
                      !storeprev = SS(m)*P1(ng(i)) + WCR(m) ! Yu-Li modified 2017.10.20
                      storeprev = SS(m)*P1(ng(i)) + WCS(m)  ! Yu-Li modified 2017.10.20
                    endif
                  ELSE
                    !unsaturated
                    storeprev = SE(P1(ng(i)),m)*wce + WCR(m)
                  ENDIF
                  
                  !change in storage at this node over a delt t
                  cstore = storenow - storeprev
                  a(i,i) = cb1*cstore
                  
!                  !mass balance only.
!                  cvol = cvol + cstore*Dt/4
                ENDDO
!                rr = area*1.0
!                IF ( Kfltyp==1 ) rr = area*xmul
!                Vol = Vol + cvol*rr
C--             compute the derivative of Bij wrt psi at each node of
C               the element
!                DO i = 1 , 4
!                  ! added and deleted start by yuli 2016.02.21 by comparing with subroutine matrix()
!                  !da(i,i) = cb1*((cg(i)) + SS(m)) !cg = dtheta/dpsi,
!		          !      !add ss(m)to stablize the solution for unsat flow
!		          !da(i,i) = cb1*((cg(i))+iwet*SS(m))         !Notice that da is derived for the storage term of Netwon raphason matrix equation
!                    da(i,i) = cb1*((cg(i))+iwet*cmul)   ! Modified by yu-li 2017.10.24
!		                !add ss(m)to stablize the solution for unsat flow
!		                !ss(m) is not a stabilizer, it is needed for saturated flow 
!		                !when using mixed Richards' equation.
!		                !comment by Deqiang July 16,2008
!		          ! added and deleted end by yuli 2016.02.21 by comparing with subroutine matrix()
!                ENDDO
c---------------------------end of modification------------------------------------
            
c           End of diagonal lumping (FD)

C-----Finite element lumping with linear variation
            elseIF ( Lump==1 .AND. Nvar==1 ) THEN   !finite element lumping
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
              !IF ( Its==2 ) THEN         !newton-raphson
              !  f(1) = area*(4.*dp(1) + 2.*dp(2) + dp(3) + 2.*dp(4))
              !  f(2) = area*(2.*dp(1) + 4.*dp(2) + 2.*dp(3) + dp(4))
              !  f(3) = area*(dp(1) + 2.*dp(2) + 4.*dp(3) + 2.*dp(4))
              !  f(4) = area*(2.*dp(1) + dp(2) + 2.*dp(3) + 4.*dp(4))
              !  DO i = 1 , 4
              !    DO j = 1 , 4
               !     da(i,j) = f(i)*dc(j)
               !   ENDDO
               ! ENDDO
              !ENDIF
            ENDIF                        !End of consistent scheme-constent weights
 
          ENDIF
C----------------------------end of retangular elements------------------------
 
 
          DO i = 2 , nus
            DO j = 1 , i - 1
              a(i,j) = a(j,i)
            ENDDO
          ENDDO
 
C--       construct element matrices
 
          ! Picard its=1
            DO i = 1 , nus
              DO j = 1 , nus
                er(i) = er(i) - a(i,j)*xmul*P1(ng(j))
                el(i,j) = el(i,j) + xmul*a(i,j)
              ENDDO
            ENDDO
        
        ENDIF ! End of IF ( Kstdy/=1 ) THEN
C----------------------------------------------------------------------------
C       End of Construction of the element matrix for transient flow
C----------------------------------------------------------------------------
 
 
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
          Gr(in) = Gr(in) - er(i)
        ENDDO
 
  
      ENDDO
C--------------End of Element loop------------------------------------------  
      return
      ENDSUBROUTINE MATRIX_F
C***********************************************************************
C-- This subroutine adds adjoint source term for adjoint equation
C***********************************************************************
      SUBROUTINE AdjointSource(dt,Gr,Kstdy,Nelem,Nnode,Nodmat,
     & time,Kfltyp,lochdata,typehdata,
     & x,y,pms,Q1,Q2)
      use material
	IMPLICIT NONE
      ! d[obs*delta(x-x0,t-t0)]/dh
      ! Why we only consider delta(x-x0)? yu-li
      INTEGER Nelem,Nnode,Nodmat(Nelem,9),TIME,Kstdy,Kfltyp,lochdata
      REAL*8 Gr(Nnode),dt,x(nnode),y(nnode)
      character*2 typehdata
      
      ! Flux ! yu-li added 2016.07
      integer ne,m,ii
      integer ng(8)
      real*8 vtot,voltot,avgp,term,xk,dx,dy,dv,pms(nnode),rc,
     & Q1(nnode),Q2(nnode),Q(nnode),dkrdh
      
      ! Moisture ! yu-li added 2016.07
      real*8 XCM
      
      INTEGER k,n
      integer nods,nus
      real*8 ddt
      
	
!--------------Add adjoint source term for adjoint equation
      ! Why need to multiply 144 or 180 when having measurement data? yu-li
      ! For stabilizing purpose?
      if(time/=1.) return
      
      N=lochdata
      if(kstdy.eq.1)then
          ddt=1 ! Steady
      else
          ddt=dt ! Transient
      endif
      
      if(typehdata=='p') then
      ! If is head measurement
          nus=4
          !if(Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0) nus=3
          
          do k=1,nus
! May have bug when observation well is on the right and upper boundaries. yu-li 2015.08.16
! Need to be fixed. yu-li 2015.08.16
!              if(nus==3) then
!                Gr(n)=Gr(nods)+60./ddt  
!              elseif(nus==4) then
              Gr(n)=Gr(n)+1.*36./ddt
!              endif
			!1./nus                     ! 144/4, 180/3
          enddo
      elseif(typehdata=='q1') then
          ! If is flux measurement
          do ne=1,nelem
            nus=4
            !if(Nodmat(ne,3)==Nodmat(ne,4) .OR. Nodmat(ne,4)==0) nus=3
              
            do ii=1,nus
              if(nodmat(ne,ii)==n)then ! If the element contains the node.
                M=NODMAT(Ne,5)
                
			  avgp=0.0
                do k=1,nus
				ng(k)=nodmat(ne,k)
				avgp=avgp+pms(ng(k))
			  enddo
                avgp=avgp/real(nus)
                term=XK(avgp,M,1)
                  
                !if(nus==4) then
                  dx=x(ng(2))-x(ng(1))
                      
                      ! The following 
					!Gr(ng(1))=Gr(ng(1))-term/4./(dx*0.5)/(dy*0.5)*((dy*0.5)*2)
					!Gr(ng(2))=Gr(ng(2))+term/4./(dx*0.5)/(dy*0.5)*((dy*0.5)*2)
					!Gr(ng(3))=Gr(ng(3))+term/4./(dx*0.5)/(dy*0.5)*((dy*0.5)*2)
					!Gr(ng(4))=Gr(ng(4))-term/4./(dx*0.5)/(dy*0.5)*((dy*0.5)*2)
                      ! equal to
					!Gr(ng(1))=Gr(ng(1))-term/dx/ddt*36. ! 144/4
					!Gr(ng(2))=Gr(ng(2))+term/dx/ddt*36.
					!Gr(ng(3))=Gr(ng(3))+term/dx/ddt*36.
					!Gr(ng(4))=Gr(ng(4))-term/dx/ddt*36.
                      
                      ! Variable Sat.
                      ! q=K(h)*del(h) could be written as K(h)*A*h=B,
                      ! where A=del(shape function)
                      
                      ! (dK(h)/dh)*A*(h+z) + K(h)*A
                  if(Kfltyp==0) then ! horizontal flow
                      Gr(ng(1))=Gr(ng(1))+
     & (dkrdh(avgp,m,1)/dx*pms(ng(1))+term/dx)/ddt*36. ! 144/4
                      Gr(ng(2))=Gr(ng(2))-
     & (dkrdh(avgp,m,1)/dx*pms(ng(2))+term/dx)/ddt*36.
                      Gr(ng(3))=Gr(ng(3))-
     & (dkrdh(avgp,m,1)/dx*pms(ng(3))+term/dx)/ddt*36.
                      Gr(ng(4))=Gr(ng(4))+
     & (dkrdh(avgp,m,1)/dx*pms(ng(4))+term/dx)/ddt*36.
                  else ! vertical flow
                      Gr(ng(1))=Gr(ng(1))+
     & (dkrdh(avgp,m,1)/dx*(pms(ng(1))+y(ng(1)))+term/dx)/ddt*36. ! 144/4
                      Gr(ng(2))=Gr(ng(2))-
     & (dkrdh(avgp,m,1)/dx*(pms(ng(2))+y(ng(2)))+term/dx)/ddt*36.
                      Gr(ng(3))=Gr(ng(3))-
     & (dkrdh(avgp,m,1)/dx*(pms(ng(3))+y(ng(3)))+term/dx)/ddt*36.
                      Gr(ng(4))=Gr(ng(4))+
     & (dkrdh(avgp,m,1)/dx*(pms(ng(4))+y(ng(4)))+term/dx)/ddt*36.
                  endif
                !endif	 !if(nus==4)then
              endif  !if(nodmat(ne,ii)==n)then
            enddo	 ! do ii=1,nus
          enddo !do i=1,ne
      elseif(typehdata=='q2') then
      ! If is flux measurement
          do ne=1,nelem
            nus=4
            !if(Nodmat(ne,3)==Nodmat(ne,4) .OR. Nodmat(ne,4)==0) nus=3
                  
            do ii=1,nus
              if(nodmat(ne,ii)==n)then ! If the element contains to the node. 
                M=NODMAT(Ne,5)
                
			  avgp=0.0
                do k=1,nus
				ng(k)=nodmat(ne,k)
				avgp=avgp+pms(ng(k))
			  enddo
                avgp=avgp/real(nus)
                term=XK(avgp,M,2)
                
                !if(nus==4) then
                  dy=y(ng(4))-y(ng(1))
                      
                  ! Variable Sat.
                  ! (dK(h)/dh)*A*(h+z) + K(h)*A
                  if(Kfltyp==0) then
					Gr(ng(1))=Gr(ng(1))+
     & (dkrdh(avgp,m,2)/dy*pms(ng(1))+term/dy)/ddt*36. ! 144/4
					Gr(ng(2))=Gr(ng(2))+
     & (dkrdh(avgp,m,2)/dy*pms(ng(2))+term/dy)/ddt*36.
					Gr(ng(3))=Gr(ng(3))-
     & (dkrdh(avgp,m,2)/dy*pms(ng(3))+term/dy)/ddt*36.
					Gr(ng(4))=Gr(ng(4))-
     & (dkrdh(avgp,m,2)/dy*pms(ng(4))+term/dy)/ddt*36.
                  else
					Gr(ng(1))=Gr(ng(1))+
     & (dkrdh(avgp,m,2)/dy*(pms(ng(1))+y(ng(1)))+term/dy)/ddt*36. ! 144/4
					Gr(ng(2))=Gr(ng(2))+
     & (dkrdh(avgp,m,2)/dy*(pms(ng(2))+y(ng(2)))+term/dy)/ddt*36.
					Gr(ng(3))=Gr(ng(3))-
     & (dkrdh(avgp,m,2)/dy*(pms(ng(3))+y(ng(3)))+term/dy)/ddt*36.
					Gr(ng(4))=Gr(ng(4))-
     & (dkrdh(avgp,m,2)/dy*(pms(ng(4))+y(ng(4)))+term/dy)/ddt*36.
                  endif
                !endif	 !if(nus==4)then
              endif  !if(nodmat(ne,ii)==n)then
            enddo	 ! do ii=1,nus
          enddo !do i=1,ne
      elseif(typehdata=='q') then
      ! If is flux measurement
          do k=1,nnode
              Q(k)=(Q1(k)**2+Q2(k)**2)**0.5
          enddo
           
          do ne=1,nelem
            nus=4
            !if(Nodmat(ne,3)==Nodmat(ne,4) .OR. Nodmat(ne,4)==0) nus=3
                  
            do ii=1,nus
              if(nodmat(ne,ii)==n)then ! If the element contains to the node.    
                M=NODMAT(Ne,5)
              
			  avgp=0.0
                do k=1,nus
				ng(k)=nodmat(ne,k)
				avgp=avgp+pms(ng(k))
			  enddo
                avgp=avgp/real(nus)
                term=XK(avgp,M,1)
                
                !if(nus==4) then
                  dx=x(ng(2))-x(ng(1))
                  dy=y(ng(4))-y(ng(1))
                      
                  ! Variable Sat.
                  ! q=K(h)*del(h) could be written as K(h)*A*h=B,
                  ! where A=del(shape function)
                      
                  ! (dK(h)/dh)*q/q*A*(h+z) + K(h)*q/q*A
                  if(Kfltyp==0) then
                  Gr(ng(1))=Gr(ng(1))
     & +(dkrdh(avgp,m,1)*pms(ng(1))+term)/dx*Q1(ng(1))/Q(ng(1))/ddt*36. ! 144/4
     & +(dkrdh(avgp,m,2)*pms(ng(1))+term)/dy*Q2(ng(1))/Q(ng(1))/ddt*36.
                  Gr(ng(2))=Gr(ng(2))
     & -(dkrdh(avgp,m,1)*pms(ng(2))+term)/dx*Q1(ng(2))/Q(ng(2))/ddt*36.
     & +(dkrdh(avgp,m,2)*pms(ng(2))+term)/dy*Q2(ng(2))/Q(ng(2))/ddt*36.
                  Gr(ng(3))=Gr(ng(3))
     & -(dkrdh(avgp,m,1)*pms(ng(3))+term)/dx*Q1(ng(3))/Q(ng(3))/ddt*36.
     & -(dkrdh(avgp,m,2)*pms(ng(3))+term)/dy*Q2(ng(3))/Q(ng(3))/ddt*36.
                  Gr(ng(4))=Gr(ng(4))
     & +(dkrdh(avgp,m,1)*pms(ng(4))+term)/dx*Q1(ng(4))/Q(ng(4))/ddt*36.
     & -(dkrdh(avgp,m,2)*pms(ng(4))+term)/dy*Q2(ng(4))/Q(ng(4))/ddt*36.
                  else
                  Gr(ng(1))=Gr(ng(1))
     & +(dkrdh(avgp,m,1)*(pms(ng(1))+y(ng(4)))+term)/
     & dx*Q1(ng(1))/Q(ng(1))/ddt*36. ! 144/4
     & +(dkrdh(avgp,m,2)*(pms(ng(1))+y(ng(4)))+term)/
     & dy*Q2(ng(1))/Q(ng(1))/ddt*36.
                  Gr(ng(2))=Gr(ng(2))
     & -(dkrdh(avgp,m,1)*(pms(ng(2))+y(ng(4)))+term)/
     & dx*Q1(ng(2))/Q(ng(2))/ddt*36.
     & +(dkrdh(avgp,m,2)*(pms(ng(2))+y(ng(4)))+term)/
     & dy*Q2(ng(2))/Q(ng(2))/ddt*36.
                  Gr(ng(3))=Gr(ng(3))
     & -(dkrdh(avgp,m,1)*(pms(ng(3))+y(ng(4)))+term)/
     & dx*Q1(ng(3))/Q(ng(3))/ddt*36.
     & -(dkrdh(avgp,m,2)*(pms(ng(3))+y(ng(4)))+term)/
     & dy*Q2(ng(3))/Q(ng(3))/ddt*36.
                  Gr(ng(4))=Gr(ng(4))
     & +(dkrdh(avgp,m,1)*(pms(ng(4))+y(ng(4)))+term)/
     & dx*Q1(ng(4))/Q(ng(4))/ddt*36.
     & -(dkrdh(avgp,m,2)*(pms(ng(4))+y(ng(4)))+term)/
     & dy*Q2(ng(4))/Q(ng(4))/ddt*36.
                  endif
                !endif	 !if(nus==4)then
              endif  !if(nodmat(ne,ii)==n)then
            enddo	 ! do ii=1,nus
          enddo !do i=1,ne
      elseif(typehdata=='w') then
      ! If is water content measurement
        do ne=1,nelem
          nus=4
          !if(Nodmat(ne,3)==Nodmat(ne,4) .OR. Nodmat(ne,4)==0) nus=3
          
          do k=1,nus
            if(nodmat(ne,k)==n) then ! If the element contains to the node.
              M=NODMAT(Ne,5)
              
			avgp=0.0
              do ii=1,nus
				ng(ii)=nodmat(ne,ii)
				avgp=avgp+pms(ng(ii))
			enddo
              avgp=avgp/real(nus)
              term=XCM(avgp,M)
              
              !if(nus==4) then
                  Gr(n)=Gr(n)+term*36./ddt ! 144/4 ! Need to be check whether + or -. yu-li
              !elseif(nus==3) then
              !    Gr(n)=Gr(n)+term*60./ddt ! 180/3 ! Need to be check whether + or -. yu-li
              !endif
            endif  !if(nodmat(ne,ii)==n)then
          enddo	 ! do k=1,nus
        enddo !do i=1,ne
      endif  
      
      return
      ENDSUBROUTINE AdjointSource
**********************************************************************
C---- FUNCTION TO EValuate the derivative of relative unsaturated
*     hydraulic conductivity with respect to head
C**********************************************************************
      real*8 FUNCTION dkrdh(H,M,I)
      ! dK(h)/dh
      ! k(h) does not include sat K.
      ! idm=3 needs to be check. yuli
	use material
!      COMMON /MAT/ SATK(3,5000),SS(5000),POR(5000),
!     *       ALPHAK(3,5000),BETAK(3,5000),ALPHAT(5000),
!     *       BETAT(5000),WCS(5000),WCR(5000),IDM(5000),
!     *       DLONG(5000),DTR(5000),DMOL(5000),BULKD(5000)
c      print*,h
	real*8 h
      ! Yu-Li check formula ok for VGM, exp, Gardner-Russo 2016.09.09
      
      IF(H.GE.0.)then
         dkrdh=0.
         RETURN
      endif
      
      ! Van Genuchten-Mualem model
      IF(IDM(M).EQ.0) THEN
        a=alphak(i,m)
        b=betak(i,m)
        ! VGM Corrected by yu-li 2016.06.16 !!! 3D need to be corrected as well. !!!
    !  dkrdh=(-2*a*(-1 + 1/b)*b*(-(a*h))**(-1 + b)*
    ! -     (1 + (-(a*h))**b)**(-2 + 1/b)*
    ! -     ((1 + (-(a*h))**b)**(-1 + 1/b))**(-0.5 + 1/(1 - 1/b))*
    ! -     (1 - (1 - ((1 + (-(a*h))**b)**(-1 + 1/b))**
    ! -           (1/(1 - 1/b)))**(1 - 1/b)))/
    ! -   (1 - ((1 + (-(a*h))**b)**(-1 + 1/b))**(1/(1 - 1/b)))**(1/b)
    ! -    - (a*(-1 + 1/b)*b*(-(a*h))**(-1 + b)*
    ! -     (1 + (-(a*h))**b)**(-2 + 1/b)*
    ! -     (1 - (1 - ((1 + (-(a*h))**b)**(-1 + 1/b))**
    ! -            (1/(1 - 1/b)))**(1 - 1/b))**2)/
    ! -   (2.*Sqrt((1 + (-(a*h))**b)**(-1 + 1/b))) 
      dkrdh=(2*a*(1 - 1/b)*b*(-(a*h))**(b-1)*
     & (1+(-(a*h))**b)**(-2.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b)))
     & /(1 - 1/(1 + (-(a*h))**b))**(1/b) 
     & - 
     & (-a)*(-0.5 + 1/(2.*b))*b*(-(a*h))**(-1 + b)*
     & (1 + (-(a*h))**b)**(-1.5 + 1/(2.*b))*
     & (1 - (1 - 1/(1 + (-(a*h))**b))**(1 - 1/b))**2

c      print*,a,b,h,dkrdh
      ! Exponential model ! Gardner-Russo model
      ELSE IF(IDM(M).EQ.1 .OR. IDM(M).EQ.2) THEN
c           XK=SATK(I,M)*EXP(ALPHAK(I,M)*H)
         dkrdh=ALPHAK(I,M)*EXP(ALPHAK(I,M)*H) ! Added by yuli 2016.06.14
         
      ELSE IF(IDM(M).EQ.3) THEN           
c          XK=SATK(I,M)/(1.+.04*H*H)**4
         write(*,*) 'This unsaturated hydraulic conductivity model not i
     *mplemented',idm(m),m
         return
c      ELSE IF(IDM(M).EQ.3) THEN
c           XK=SATK(I,M)*(1.+.01*H)
      ENDIF
      RETURN
      ENDfunction dkrdh  