**********************************************************************
C---- this subroutine forms the element flow matrices and assembles them
C---- consistent or lumped scheme can be used to evaluate B matrix
C**********************************************************************
*  Subroutine to set up coefficient matrix for adjoint sensitivity to f
*  Vector p is mean pressure head at time k
*  Vector p1 is adjoint state at time k-1
*  Vector pms is the mean pressure at state.
*  Time integration is fully implicit
      SUBROUTINE MATRIX_f3D(CC,CL,CR,DT,KODE,KSTDY,LUMP,
     *  MBAND,NCONCT,NELEM,NNODE,NODMAT,NT,pms,P1,Q,
     *  TIME,X,Y,Z)
      
	use material
      implicit none
      
      REAL*8 dt
      real*8 avghead,F,H1,H2,H3,H4,H5,H6,H7,H8,u,v,w
      integer KODE(NNODE),NCONCT(NNODE,MBAND),NODMAT(NELEM,9),
     & NT(NNODE),NG(8)
      real*8 CC(NELEM,3,3),CL(NNODE,MBAND),CR(NNODE),
     *  P1(NNODE),Q(NNODE),X(NNODE),
     *  Y(NNODE),Z(NNODE),pms(nnode),ag(8)
      real*8 AXX(8,8),AXY(8,8),AXZ(8,8),AYY(8,8),AYZ(8,8),AZZ(8,8),
     * BI(3),CI(3),CG(8),ER(8),EL(8,8),F1(8),F2(8),F3(8),PG(8),
     * XXK(8),XYK(8),XZK(8),YYK(8),YZK(8),ZZK(8)

	integer time
	real*8 a(4),b(4),c(4),d(4),vol,area
	real*8 CXX(4,4),CXY(4,4),CXZ(4,4),CYY(4,4),CYZ(4,4),CZZ(4,4)
	real*8,allocatable:: flux(:)
      
      integer i,j,k,m,n,ii,jj
      integer nus
      real*8 XI1,XI2,AXX1,AXX2,AXX3,AXY1,AXY2,AXY3,AYY1,AYY2,AYY3,
     & C11,C12,C13,C22,C23,C33,w1,w2,w3,PK11,PK22,PK33
      real*8 xk,xcm,se
      
      integer in,iwet,jn,kstdy,lump,mband,nelem,nnode
      real*8 c2,c4,c8,cb,avgp
		

C----
C---- initialize flux vector,right hand vector CR and LHS coeff. matrix CL
c      open(unit=69,file='amat.out')
	allocate(flux(nnode))
	flux=0.0
      XI1=0.
      XI2=0.
      DO 10 I=1,NNODE
 10   CR(I)=0.
      DO 20 I=1,NNODE
      DO 20 J=1,MBAND
 20   CL(I,J)=0.
********************************************************************
* this version only does cubic rectangular elements 
* Adjoint state log conductivity is scalar and presumed to be so 
* in the input file.  Conductivity tensor is an artifact of code 
* borrowed from MMOC3
* Tetrahedron is added Aug. 2008
********************************************************************
C---- Main loop for calculation of element matrices starts here
      DO 30 N=1,NELEM
      M=NODMAT(N,9)
      NUS=8
      !IF(NODMAT(N,7).EQ.0) NUS=6
      !IF(NODMAT(N,5).EQ.0) NUS=4  !ADDED BY Junfeng
      IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
      IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4

C---- initialize ER(I) array --CR element matrix
C----          EL(I,J) array --CL element matrix.
      DO 40 I=1,NUS
C---- NG is the global node number
      NG(I)=NODMAT(N,I)
      ER(I)=0.
      F1(I)=0.
      DO 40 J=1,NUS
 40   EL(I,J)=0.
C---- determine unsaturated variables for corner nodes
	!using average head to determinate IWET
      IWET=0
	avgp=0.0
	do i=1,nus
		avgp=avgp+pms(ng(i))
	enddo
	avgp=avgp/real(nus)
	if (avgp >= 0) IWET=1
      DO 50 I=1,NUS
      PG(I)=pms(NG(I))
C---- determine the principal unsaturated conductivity PK11,PK22 and PK33
C---- and the moisture capacity term CG(K)
      IF(PG(I).GE.0.) THEN
C---- if this node is saturated
        PK11=SATK(1,M)
        PK22=SATK(2,M)
        PK33=SATK(3,M)
        CG(I)=0.
        !IWET=1
      ELSE
C---- if the node is unsaturated
        PK11=XK(PG(I),M,1)
        PK22=XK(PG(I),M,2)
        PK33=XK(PG(I),M,3)
        CG(I)=XCM(PG(I),M)
      ENDIF
C---- determine conductivity tensor
      XXK(I)=PK11*CC(N,1,1)*CC(N,1,1)+PK22*CC(N,1,2)*CC(N,1,2)+
     *       PK33*CC(N,1,3)*CC(N,1,3)
      XYK(I)=PK11*CC(N,1,1)*CC(N,2,1)+PK22*CC(N,1,2)*CC(N,2,2)+
     *       PK33*CC(N,1,3)*CC(N,2,3)
      XZK(I)=PK11*CC(N,3,1)*CC(N,1,1)+PK22*CC(N,3,2)*CC(N,1,2)+
     *       PK33*CC(N,3,3)*CC(N,1,3)
      YYK(I)=PK11*CC(N,2,1)*CC(N,2,1)+PK22*CC(N,2,2)*CC(N,2,2)+
     *       PK33*CC(N,2,3)*CC(N,2,3)
      YZK(I)=PK11*CC(N,2,1)*CC(N,3,1)+PK22*CC(N,2,2)*CC(N,3,2)+
     *       PK33*CC(N,2,3)*CC(N,3,3)
	XZK(I)=0.0
	YZK(I)=0.0
 50   ZZK(I)=PK11*CC(N,3,1)*CC(N,3,1)+PK22*CC(N,3,2)*CC(N,3,2)+
     *       PK33*CC(N,3,3)*CC(N,3,3)

C---- compute element matrices for triangular element
      IF(NUS.EQ.4) THEN  !for Tetrahedron element
C--------------------    TETRAHEDRON ELEMENTS --------------------------
C        compute element matrices for tetrahedron element
C----------------------------------------------------------------------
	call Tetraparameters(x,y,z,ng,a,b,c,d,vol,nnode)
      DO 99 I=1,4
	DO 98 J=1,4
        CXX(I,J)=B(I)*B(J)/VOL/144.
	  CXY(I,J)=(B(I)*C(J)+B(J)*C(I))/VOL/144.
        CXZ(I,J)=(B(I)*D(J)+B(J)*D(I))/VOL/144.
	  CYY(I,J)=C(I)*C(J)/VOL/144.
	  CYZ(I,J)=(C(I)*D(J)+C(J)*D(I))/VOL/144.
	  CZZ(I,J)=D(I)*D(J)/VOL/144.
98    CONTINUE
99    CONTINUE

      DO 97 II=1,4
	DO 96 JJ=1,4
        AXX(II,JJ)=CXX(II,JJ)*(XXK(1)+XXK(2)+XXK(3)+XXK(4))
	  AXY(II,JJ)=CXY(II,JJ)*(XYK(1)+XYK(2)+XYK(3)+XYK(4))
	  AXZ(II,JJ)=CXZ(II,JJ)*(XZK(1)+XZK(2)+XZK(3)+XZK(4))
	  AYY(II,JJ)=CYY(II,JJ)*(YYK(1)+YYK(2)+YYK(3)+YYK(4))
        AYZ(II,JJ)=CYZ(II,JJ)*(YZK(1)+YZK(2)+YZK(3)+YZK(4))
	  AZZ(II,JJ)=CZZ(II,JJ)*(ZZK(1)+ZZK(2)+ZZK(3)+ZZK(4))
96    CONTINUE
97    CONTINUE

       DO 95 I=1,4
        DO 94 J=1,4
        AXX(I,J)=AXX(I,J)+AXY(I,J)+AXZ(I,J)+AYY(I,J)+AYZ(I,J)+AZZ(I,J)
94     CONTINUE
95     CONTINUE
C-------------------- END OF TETRAHEDRON ELEMENTS --------------------------
	ELSE if (nus==6) then ! Triangular prism element
	 call prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)
C----   compute the elements of the coefficient matrix,Aij
        C11=W2/AREA/144.
        C12=1./72.
        C22=AREA/W2/120.
	  !terms for Kxx
        AXX1=C11*(3.*XXK(1)+3.*XXK(2)+3.*XXK(3)+XXK(4)+XXK(5)+XXK(6))
        AXX2=C11*(XXK(1)+XXK(2)+XXK(3)+XXK(4)+XXK(5)+XXK(6))
        AXX3=C11*(XXK(1)+XXK(2)+XXK(3)+3.*XXK(4)+3.*XXK(5)+3.*XXK(6))
        DO 60 I=1,3
        DO 60 J=I,3
        AXX(I,J)=BI(I)*BI(J)*AXX1
 60     AXX(I+3,J+3)=BI(I)*BI(J)*AXX3
        DO 70 I=1,3
        DO 70 J=1,3
 70     AXX(I,J+3)=BI(I)*BI(J)*AXX2
	  !terms for Kxy
        AXY1=C11*(3.*XYK(1)+3.*XYK(2)+3.*XYK(3)+XYK(4)+XYK(5)+XYK(6))
        AXY2=C11*(XYK(1)+XYK(2)+XYK(3)+XYK(4)+XYK(5)+XYK(6))
        AXY3=C11*(XYK(1)+XYK(2)+XYK(3)+3.*XYK(4)+3.*XYK(5)+3.*XYK(6))
        DO 100 I=1,3
        DO 100 J=I,3
        AXY(I,J)=AXY1*(BI(I)*CI(J)+BI(J)*CI(I))
 100    AXY(I+3,J+3)=AXY3*(BI(I)*CI(J)+BI(J)*CI(I))
        DO 110 I=1,3
        DO 110 J=1,3
 110    AXY(I,J+3)=AXY2*(BI(I)*CI(J)+BI(J)*CI(I))
        !terms for Kxz
        F1(1)=C12*(4.*XzK(1)+2.*XzK(2)+2.*XzK(3)+2.*XzK(4)+XzK(5)+
     *        XzK(6))
        F1(2)=C12*(2.*XzK(1)+4.*XzK(2)+2.*XzK(3)+XzK(4)+2.*XzK(5)+
     *        XzK(6))
        F1(3)=C12*(2.*XzK(1)+2.*XzK(2)+4.*XzK(3)+XzK(4)+XzK(5)+2.*
     *        XzK(6))
        F1(4)=C12*(2.*XzK(1)+XzK(2)+XzK(3)+4.*XzK(4)+2.*XzK(5)+2.*
     *        XzK(6))
        F1(5)=C12*(XzK(1)+2.*XzK(2)+XzK(3)+2.*XzK(4)+4.*XzK(5)+2.*
     *        XzK(6))
        F1(6)=C12*(XzK(1)+XzK(2)+2.*XzK(3)+2.*XzK(4)+2.*XzK(5)+4.*
     *        XzK(6))
        DO 80 I=1,3
        DO 80 J=I,3
        AXz(I,J)=-BI(I)*F1(J)-BI(J)*F1(I)
 80     AXz(I+3,J+3)=BI(I)*F1(J+3)+BI(J)*F1(I+3)
        DO 90 I=1,3
        DO 90 J=1,3
 90     AXz(I,J+3)=BI(I)*F1(J)-BI(J)*F1(I+3)
	  !terms for Kyy	
        AYY1=C11*(3.*YYK(1)+3.*YYK(2)+3.*YYK(3)+YYK(4)+YYK(5)+YYK(6))
        AYY2=C11*(YYK(1)+YYK(2)+YYK(3)+YYK(4)+YYK(5)+YYK(6))
        AYY3=C11*(YYK(1)+YYK(2)+YYK(3)+3.*YYK(4)+3.*YYK(5)+3.*YYK(6))
        DO 150 I=1,3
        DO 150 J=I,3
        AYY(I,J)=CI(I)*CI(J)*AYY1
 150    AYY(I+3,J+3)=CI(I)*CI(J)*AYY3
        DO 160 I=1,3
        DO 160 J=1,3
 160    AYY(I,J+3)=CI(I)*CI(J)*AYY2
	  !terms for Kyz
        F1(1)=C12*(4.*YZK(1)+2.*YZK(2)+2.*YZK(3)+2.*YZK(4)+YZK(5)+
     *        YZK(6))
        F1(2)=C12*(2.*YZK(1)+4.*YZK(2)+2.*YZK(3)+YZK(4)+2.*YZK(5)+
     *        YZK(6))
        F1(3)=C12*(2.*YZK(1)+2.*YZK(2)+4.*YZK(3)+YZK(4)+YZK(5)+
     *        2.*YZK(6))
        F1(4)=C12*(2.*YZK(1)+YZK(2)+YZK(3)+4.*YZK(4)+2.*YZK(5)+
     *        2.*YZK(6))
        F1(5)=C12*(YZK(1)+2.*YZK(2)+YZK(3)+2.*YZK(4)+4.*YZK(5)+
     *        2.*YZK(6))
        F1(6)=C12*(YZK(1)+YZK(2)+2.*YZK(3)+2.*YZK(4)+2.*YZK(5)+
     *        4.*YZK(6))
        DO 130 I=1,3
        DO 130 J=I,3
        AYZ(I,J)=-CI(I)*F1(J)-CI(J)*F1(I)
 130    AYZ(I+3,J+3)=CI(I)*F1(J+3)+CI(J)*F1(I+3)
        DO 140 I=1,3
        DO 140 J=1,3
 140    AYZ(I,J+3)=CI(I)*F1(J)-CI(J)*F1(I+3)
	  !terms for Kzz
        Azz(1,1)=C22*(6.*zzK(1)+2.*zzK(2)+2.*zzK(3)+6.*zzK(4)+2.*zzK(5)+
     *           2.*zzK(6))
        Azz(1,2)=C22*(2.*zzK(1)+2.*zzK(2)+zzK(3)+2.*zzK(4)+2.*zzK(5)+
     *           zzK(6))
        Azz(1,3)=C22*(2.*zzK(1)+zzK(2)+2.*zzK(3)+2.*zzK(4)+zzK(5)+
     *           2.*zzK(6))
        Azz(2,2)=C22*(2.*zzK(1)+6.*zzK(2)+2.*zzK(3)+2.*zzK(4)+6.*zzK(5)+
     *           2.*zzK(6))
        Azz(2,3)=C22*(zzK(1)+2.*zzK(2)+2.*zzK(3)+zzK(4)+2.*zzK(5)+
     *           2.*zzK(6))
        Azz(3,3)=C22*(2.*zzK(1)+2.*zzK(2)+6.*zzK(3)+2.*zzK(4)+2.*zzK(5)+
     *           6.*zzK(6))
        Azz(2,4)=-Azz(1,2)
        Azz(3,4)=-Azz(1,3)
        Azz(3,5)=-Azz(2,3)
        DO 120 I=1,3
        DO 120 J=I,3
        Azz(I,J+3)=-Azz(I,J)
 120    Azz(I+3,J+3)=Azz(I,J)
	  !add all terms 
        DO 170 I=1,6
        DO 170 J=I,6
 170    AXX(I,J)=AXX(I,J)+AXY(I,J)+AXZ(I,J)+AYY(I,J)+AYZ(I,J)+AZZ(I,J)
!---------end of triangular prism element
      ELSE
C---- compute element matrices for rectangular element
* This sets up the diffusion part of the adjoint sensitivity equation
*
        W1=X(NG(2))-X(NG(1))
        W2=Y(NG(5))-Y(NG(1))
        W3=Z(NG(4))-Z(NG(1))
	VOL=W1*W2*W3
C----   compute the elements of the coefficient matrix,Aij
        C11=W2*W3/288./W1
        C12=W3/432.
        C13=W2/432.
        C22=W3*W1/288./W2
        C23=W1/432.
        C33=W1*W2/288./W3
        AXX(1,1)=C11*(9.*XXK(1)+9.*XXK(2)+3.*XXK(3)+3.*XXK(4)+3.*XXK(5)+
     *           3.*XXK(6)+XXK(7)+XXK(8))
        AXX(1,2)=-AXX(1,1)
        AXX(1,3)=-C11*(3.*XXK(1)+3.*XXK(2)+3.*XXK(3)+3.*XXK(4)+XXK(5)+
     *           XXK(6)+XXK(7)+XXK(8))
        AXX(1,4)=-AXX(1,3)
        AXX(1,5)=C11*(3.*XXK(1)+3.*XXK(2)+XXK(3)+XXK(4)+3.*XXK(5)+
     *           3.*XXK(6)+XXK(7)+XXK(8))
        AXX(1,6)=-AXX(1,5)
        AXX(1,7)=-C11*(XXK(1)+XXK(2)+XXK(3)+XXK(4)+XXK(5)+XXK(6)+
     *           XXK(7)+XXK(8))
        AXX(1,8)=-AXX(1,7)
        AXX(2,2)=AXX(1,1)
        AXX(2,3)=AXX(1,4)
        AXX(2,4)=AXX(1,3)
        AXX(2,5)=AXX(1,6)
        AXX(2,6)=AXX(1,5)
        AXX(2,7)=AXX(1,8)
        AXX(2,8)=AXX(1,7)
        AXX(3,3)=C11*(3.*XXK(1)+3.*XXK(2)+9.*XXK(3)+9.*XXK(4)+XXK(5)+
     *           XXK(6)+3.*XXK(7)+3.*XXK(8))
        AXX(3,4)=-AXX(3,3)
        AXX(3,5)=AXX(1,7)
        AXX(3,6)=AXX(1,8)
        AXX(3,7)=C11*(XXK(1)+XXK(2)+3.*XXK(3)+3.*XXK(4)+XXK(5)+XXK(6)+
     *           3.*XXK(7)+3.*XXK(8))
        AXX(3,8)=-AXX(3,7)
        AXX(4,4)=AXX(3,3)
        AXX(4,5)=AXX(3,6)
        AXX(4,6)=AXX(3,5)
        AXX(4,7)=AXX(3,8)
        AXX(4,8)=AXX(3,7)
        AXX(5,5)=C11*(3.*XXK(1)+3.*XXK(2)+XXK(3)+XXK(4)+9.*XXK(5)+
     *           9.*XXK(6)+3.*XXK(7)+3.*XXK(8))
        AXX(5,6)=-AXX(5,5)
        AXX(5,7)=-C11*(XXK(1)+XXK(2)+XXK(3)+XXK(4)+3.*XXK(5)+3.*XXK(6)+
     *           3.*XXK(7)+3.*XXK(8))
        AXX(5,8)=-AXX(5,7)
        AXX(6,6)=AXX(5,5)
        AXX(6,7)=AXX(5,8)
        AXX(6,8)=AXX(5,7)
        AXX(7,7)=C11*(XXK(1)+XXK(2)+3.*XXK(3)+3.*XXK(4)+3.*XXK(5)+
     *           3.*XXK(6)+9.*XXK(7)+9.*XXK(8))
        AXX(7,8)=-AXX(7,7)
        AXX(8,8)=AXX(7,7)
        AXY(1,1)=C12*(24.*XYK(1)+12.*XYK(2)+4.*XYK(3)+8.*XYK(4)+
     *           12.*XYK(5)+6.*XYK(6)+2.*XYK(7)+4.*XYK(8))
        AXY(1,2)=C12*(-6.*XYK(1)+6.*XYK(2)+2.*XYK(3)-2.*XYK(4)-
     *           3.*XYK(5)+3.*XYK(6)+XYK(7)-XYK(8))
        AXY(1,3)=C12*(-2.*XYK(1)+2.*XYK(2)+2.*XYK(3)-2.*XYK(4)-XYK(5)+
     *           XYK(6)+XYK(7)-XYK(8))
        AXY(1,4)=C12*(8.*XYK(1)+4.*XYK(2)+4.*XYK(3)+8.*XYK(4)+4.*XYK(5)+
     *           2.*XYK(6)+2.*XYK(7)+4.*XYK(8))
        AXY(1,5)=C12*(-6.*XYK(1)-3.*XYK(2)-XYK(3)-2.*XYK(4)+6.*XYK(5)+
     *           3.*XYK(6)+XYK(7)+2.*XYK(8))
        AXY(1,6)=-C12*(12.*XYK(1)+15.*XYK(2)+5.*XYK(3)+4.*XYK(4)+
     *           15.*XYK(5)+12.*XYK(6)+4.*XYK(7)+5.*XYK(8))
        AXY(1,7)=-C12*(4.*XYK(1)+5.*XYK(2)+5.*XYK(3)+4.*XYK(4)+
     *           5.*XYK(5)+4.*XYK(6)+4.*XYK(7)+5.*XYK(8))
        AXY(1,8)=C12*(-2.*XYK(1)-XYK(2)-XYK(3)-2.*XYK(4)+2.*XYK(5)+
     *           XYK(6)+XYK(7)+2.*XYK(8))
        AXY(2,2)=-C12*(12.*XYK(1)+24.*XYK(2)+8.*XYK(3)+4.*XYK(4)+
     *           6.*XYK(5)+12.*XYK(6)+4.*XYK(7)+2.*XYK(8))
        AXY(2,3)=-C12*(4.*XYK(1)+8.*XYK(2)+8.*XYK(3)+4.*XYK(4)+
     *           2.*XYK(5)+4.*XYK(6)+4.*XYK(7)+2.*XYK(8))
        AXY(2,4)=AXY(1,3)
        AXY(2,5)=C12*(15.*XYK(1)+12.*XYK(2)+4.*XYK(3)+5.*XYK(4)+
     *           12.*XYK(5)+15.*XYK(6)+5.*XYK(7)+4.*XYK(8))
        AXY(2,6)=C12*(3.*XYK(1)+6.*XYK(2)+2.*XYK(3)+XYK(4)-3.*XYK(5)-
     *           6.*XYK(6)-2.*XYK(7)-XYK(8))
        AXY(2,7)=C12*(XYK(1)+2.*XYK(2)+2.*XYK(3)+XYK(4)-XYK(5)-
     *           2.*XYK(6)-2.*XYK(7)-XYK(8))
        AXY(2,8)=C12*(5.*XYK(1)+4.*XYK(2)+4.*XYK(3)+5.*XYK(4)+4.*XYK(5)+
     *           5.*XYK(6)+5.*XYK(7)+4.*XYK(8))
        AXY(3,3)=-C12*(4.*XYK(1)+8.*XYK(2)+24.*XYK(3)+12.*XYK(4)+
     *           2.*XYK(5)+4.*XYK(6)+12.*XYK(7)+6.*XYK(8))
        AXY(3,4)=C12*(-2.*XYK(1)+2.*XYK(2)+6.*XYK(3)-6.*XYK(4)-XYK(5)+
     *           XYK(6)+3.*XYK(7)-3.*XYK(8))
        AXY(3,5)=AXY(2,8)
        AXY(3,6)=AXY(2,7)
        AXY(3,7)=C12*(XYK(1)+2.*XYK(2)+6.*XYK(3)+3.*XYK(4)-XYK(5)-
     *           2.*XYK(6)-6.*XYK(7)-3.*XYK(8))
        AXY(3,8)=C12*(5.*XYK(1)+4.*XYK(2)+12.*XYK(3)+15.*XYK(4)+
     *           4.*XYK(5)+5.*XYK(6)+15.*XYK(7)+12.*XYK(8))
        AXY(4,4)=C12*(8.*XYK(1)+4.*XYK(2)+12.*XYK(3)+24.*XYK(4)+
     *           4.*XYK(5)+2.*XYK(6)+6.*XYK(7)+12.*XYK(8))
        AXY(4,5)=AXY(1,8)
        AXY(4,6)=AXY(1,7)
        AXY(4,7)=-C12*(4.*XYK(1)+5.*XYK(2)+15.*XYK(3)+12.*XYK(4)+
     *           5.*XYK(5)+4.*XYK(6)+12.*XYK(7)+15.*XYK(8))
        AXY(4,8)=C12*(-2.*XYK(1)-XYK(2)-3.*XYK(3)-6.*XYK(4)+2.*XYK(5)+
     *           XYK(6)+3.*XYK(7)+6.*XYK(8))
        AXY(5,5)=-C12*(12.*XYK(1)+6.*XYK(2)+2.*XYK(3)+4.*XYK(4)+
     *           24.*XYK(5)+12.*XYK(6)+4.*XYK(7)+8.*XYK(8))
        AXY(5,6)=C12*(3.*XYK(1)-3.*XYK(2)-XYK(3)+XYK(4)+6.*XYK(5)-
     *           6.*XYK(6)-2.*XYK(7)+2.*XYK(8))
        AXY(5,7)=C12*(XYK(1)-XYK(2)-XYK(3)+XYK(4)+2.*XYK(5)-2.*XYK(6)-
     *           2.*XYK(7)+2.*XYK(8))
        AXY(5,8)=-C12*(4.*XYK(1)+2.*XYK(2)+2.*XYK(3)+4.*XYK(4)+
     *           8.*XYK(5)+4.*XYK(6)+4.*XYK(7)+8.*XYK(8))
        AXY(6,6)=C12*(6.*XYK(1)+12.*XYK(2)+4.*XYK(3)+2.*XYK(4)+
     *           12.*XYK(5)+24.*XYK(6)+8.*XYK(7)+4.*XYK(8))
        AXY(6,7)=C12*(2.*XYK(1)+4.*XYK(2)+4.*XYK(3)+2.*XYK(4)+4.*XYK(5)+
     *           8.*XYK(6)+8.*XYK(7)+4.*XYK(8))
        AXY(6,8)=AXY(5,7)
        AXY(7,7)=C12*(2.*XYK(1)+4.*XYK(2)+12.*XYK(3)+6.*XYK(4)+
     *           4.*XYK(5)+8.*XYK(6)+24.*XYK(7)+12.*XYK(8))
        AXY(7,8)=C12*(XYK(1)-XYK(2)-3.*XYK(3)+3.*XYK(4)+2.*XYK(5)-
     *           2.*XYK(6)-6.*XYK(7)+6.*XYK(8))
        AXY(8,8)=-C12*(4.*XYK(1)+2.*XYK(2)+6.*XYK(3)+12.*XYK(4)+
     *           8.*XYK(5)+4.*XYK(6)+12.*XYK(7)+24.*XYK(8))
        AXZ(1,1)=C13*(24.*XZK(1)+12.*XZK(2)+6.*XZK(3)+12.*XZK(4)+
     *           8.*XZK(5)+4.*XZK(6)+2.*XZK(7)+4.*XZK(8))
        AXZ(1,2)=C13*(-6.*XZK(1)+6.*XZK(2)+3.*XZK(3)-3.*XZK(4)-
     *           2.*XZK(5)+2.*XZK(6)+XZK(7)-XZK(8))
        AXZ(1,3)=-C13*(12.*XZK(1)+15.*XZK(2)+12.*XZK(3)+15.*XZK(4)+
     *           4.*XZK(5)+5.*XZK(6)+4.*XZK(7)+5.*XZK(8))
        AXZ(1,4)=C13*(-6.*XZK(1)-3.*XZK(2)+3.*XZK(3)+6.*XZK(4)-
     *           2.*XZK(5)-XZK(6)+XZK(7)+2.*XZK(8))
        AXZ(1,5)=C13*(8.*XZK(1)+4.*XZK(2)+2.*XZK(3)+4.*XZK(4)+8.*XZK(5)+
     *           4.*XZK(6)+2.*XZK(7)+4.*XZK(8))
        AXZ(1,6)=C13*(-2.*XZK(1)+2.*XZK(2)+XZK(3)-XZK(4)-2.*XZK(5)+
     *           2.*XZK(6)+XZK(7)-XZK(8))
        AXZ(1,7)=-C13*(4.*XZK(1)+5.*XZK(2)+4.*XZK(3)+5.*XZK(4)+
     *           4.*XZK(5)+5.*XZK(6)+4.*XZK(7)+5.*XZK(8))
        AXZ(1,8)=C13*(-2.*XZK(1)-XZK(2)+XZK(3)+2.*XZK(4)-2.*XZK(5)-
     *           XZK(6)+XZK(7)+2.*XZK(8))
        AXZ(2,2)=-C13*(12.*XZK(1)+24.*XZK(2)+12.*XZK(3)+6.*XZK(4)+
     *           4.*XZK(5)+8.*XZK(6)+4.*XZK(7)+2.*XZK(8))
        AXZ(2,3)=C13*(3.*XZK(1)+6.*XZK(2)-6.*XZK(3)-3.*XZK(4)+XZK(5)+
     *           2.*XZK(6)-2.*XZK(7)-XZK(8))
        AXZ(2,4)=C13*(15.*XZK(1)+12.*XZK(2)+15.*XZK(3)+12.*XZK(4)+
     *           5.*XZK(5)+4.*XZK(6)+5.*XZK(7)+4.*XZK(8))
        AXZ(2,5)=AXZ(1,6)
        AXZ(2,6)=-C13*(4.*XZK(1)+8.*XZK(2)+4.*XZK(3)+2.*XZK(4)+
     *           4.*XZK(5)+8.*XZK(6)+4.*XZK(7)+2.*XZK(8))
        AXZ(2,7)=C13*(XZK(1)+2.*XZK(2)-2.*XZK(3)-XZK(4)+XZK(5)+
     *           2.*XZK(6)-2.*XZK(7)-XZK(8))
        AXZ(2,8)=C13*(5.*XZK(1)+4.*XZK(2)+5.*XZK(3)+4.*XZK(4)+5.*XZK(5)+
     *           4.*XZK(6)+5.*XZK(7)+4.*XZK(8))
        AXZ(3,3)=C13*(6.*XZK(1)+12.*XZK(2)+24.*XZK(3)+12.*XZK(4)+
     *           2.*XZK(5)+4.*XZK(6)+8.*XZK(7)+4.*XZK(8))
        AXZ(3,4)=C13*(3.*XZK(1)-3.*XZK(2)-6.*XZK(3)+6.*XZK(4)+XZK(5)-
     *           XZK(6)-2.*XZK(7)+2.*XZK(8))
        AXZ(3,5)=AXZ(1,7)
        AXZ(3,6)=AXZ(2,7)
        AXZ(3,7)=C13*(2.*XZK(1)+4.*XZK(2)+8.*XZK(3)+4.*XZK(4)+
     *           2.*XZK(5)+4.*XZK(6)+8.*XZK(7)+4.*XZK(8))
        AXZ(3,8)=C13*(XZK(1)-XZK(2)-2.*XZK(3)+2.*XZK(4)+XZK(5)-XZK(6)-
     *           2.*XZK(7)+2.*XZK(8))
        AXZ(4,4)=-C13*(12.*XZK(1)+6.*XZK(2)+12.*XZK(3)+24.*XZK(4)+
     *           4.*XZK(5)+2.*XZK(6)+4.*XZK(7)+8.*XZK(8))
        AXZ(4,5)=AXZ(1,8)
        AXZ(4,6)=AXZ(2,8)
        AXZ(4,7)=AXZ(3,8)
        AXZ(4,8)=-C13*(4.*XZK(1)+2.*XZK(2)+4.*XZK(3)+8.*XZK(4)+
     *           4.*XZK(5)+2.*XZK(6)+4.*XZK(7)+8.*XZK(8))
        AXZ(5,5)=C13*(8.*XZK(1)+4.*XZK(2)+2.*XZK(3)+4.*XZK(4)+
     *           24.*XZK(5)+12.*XZK(6)+6.*XZK(7)+12.*XZK(8))
        AXZ(5,6)=C13*(-2.*XZK(1)+2.*XZK(2)+XZK(3)-XZK(4)-6.*XZK(5)+
     *           6.*XZK(6)+3.*XZK(7)-3.*XZK(8))
        AXZ(5,7)=-C13*(4.*XZK(1)+5.*XZK(2)+4.*XZK(3)+5.*XZK(4)+
     *           12.*XZK(5)+15.*XZK(6)+12.*XZK(7)+15.*XZK(8))
        AXZ(5,8)=C13*(-2.*XZK(1)-XZK(2)+XZK(3)+2.*XZK(4)-6.*XZK(5)-
     *           3.*XZK(6)+3.*XZK(7)+6.*XZK(8))
        AXZ(6,6)=-C13*(4.*XZK(1)+8.*XZK(2)+4.*XZK(3)+2.*XZK(4)+
     *           12.*XZK(5)+24.*XZK(6)+12.*XZK(7)+6.*XZK(8))
        AXZ(6,7)=C13*(XZK(1)+2.*XZK(2)-2.*XZK(3)-XZK(4)+3.*XZK(5)+
     *           6.*XZK(6)-6.*XZK(7)-3.*XZK(8))
        AXZ(6,8)=C13*(5.*XZK(1)+4.*XZK(2)+5.*XZK(3)+4.*XZK(4)+
     *           15.*XZK(5)+12.*XZK(6)+15.*XZK(7)+12.*XZK(8))
        AXZ(7,7)=C13*(2.*XZK(1)+4.*XZK(2)+8.*XZK(3)+4.*XZK(4)+6.*XZK(5)+
     *           12.*XZK(6)+24.*XZK(7)+12.*XZK(8))
        AXZ(7,8)=C13*(XZK(1)-XZK(2)-2.*XZK(3)+2.*XZK(4)+3.*XZK(5)-
     *           3.*XZK(6)-6.*XZK(7)+6.*XZK(8))
        AXZ(8,8)=-C13*(4.*XZK(1)+2.*XZK(2)+4.*XZK(3)+8.*XZK(4)+
     *           12.*XZK(5)+6.*XZK(6)+12.*XZK(7)+24.*XZK(8))
        AYY(1,1)=C22*(9.*YYK(1)+3.*YYK(2)+YYK(3)+3.*YYK(4)+9.*YYK(5)+
     *           3.*YYK(6)+YYK(7)+3.*YYK(8))
        AYY(1,2)=C22*(3.*YYK(1)+3.*YYK(2)+YYK(3)+YYK(4)+3.*YYK(5)+
     *           3.*YYK(6)+YYK(7)+YYK(8))
        AYY(1,3)=C22*(YYK(1)+YYK(2)+YYK(3)+YYK(4)+YYK(5)+YYK(6)+YYK(7)+
     *           YYK(8))
        AYY(1,4)=C22*(3.*YYK(1)+YYK(2)+YYK(3)+3.*YYK(4)+3.*YYK(5)+
     *           YYK(6)+YYK(7)+3.*YYK(8))
        AYY(1,5)=-AYY(1,1)
        AYY(1,6)=-AYY(1,2)
        AYY(1,7)=-AYY(1,3)
        AYY(1,8)=-AYY(1,4)
        AYY(2,2)=C22*(3.*YYK(1)+9.*YYK(2)+3.*YYK(3)+YYK(4)+3.*YYK(5)+
     *           9.*YYK(6)+3.*YYK(7)+YYK(8))
        AYY(2,3)=C22*(YYK(1)+3.*YYK(2)+3.*YYK(3)+YYK(4)+YYK(5)+
     *           3.*YYK(6)+3.*YYK(7)+YYK(8))
        AYY(2,4)=AYY(1,3)
        AYY(2,5)=AYY(1,6)
        AYY(2,6)=-AYY(2,2)
        AYY(2,7)=-AYY(2,3)
        AYY(2,8)=AYY(1,7)
        AYY(3,3)=C22*(YYK(1)+3.*YYK(2)+9.*YYK(3)+3.*YYK(4)+YYK(5)+
     *           3.*YYK(6)+9.*YYK(7)+3.*YYK(8))
        AYY(3,4)=C22*(YYK(1)+YYK(2)+3.*YYK(3)+3.*YYK(4)+YYK(5)+YYK(6)+
     *           3.*YYK(7)+3.*YYK(8))
        AYY(3,5)=AYY(2,8)
        AYY(3,6)=AYY(2,7)
        AYY(3,7)=-AYY(3,3)
        AYY(3,8)=-AYY(3,4)
        AYY(4,4)=C22*(3.*YYK(1)+YYK(2)+3.*YYK(3)+9.*YYK(4)+3.*YYK(5)+
     *           YYK(6)+3.*YYK(7)+9.*YYK(8))
        AYY(4,5)=AYY(1,8)
        AYY(4,6)=AYY(2,8)
        AYY(4,7)=AYY(3,8)
        AYY(4,8)=-AYY(4,4)
        AYY(5,5)=AYY(1,1)
        AYY(5,6)=AYY(1,2)
        AYY(5,7)=AYY(1,3)
        AYY(5,8)=AYY(1,4)
        AYY(6,6)=AYY(2,2)
        AYY(6,7)=AYY(2,3)
        AYY(6,8)=AYY(2,4)
        AYY(7,7)=AYY(3,3)
        AYY(7,8)=AYY(3,4)
        AYY(8,8)=AYY(4,4)
        AYZ(1,1)=C23*(24.*YZK(1)+8.*YZK(2)+4.*YZK(3)+12.*YZK(4)+
     *           12.*YZK(5)+4.*YZK(6)+2.*YZK(7)+6.*YZK(8))
        AYZ(1,2)=C23*(8.*YZK(1)+8.*YZK(2)+4.*YZK(3)+4.*YZK(4)+
     *           4.*YZK(5)+4.*YZK(6)+2.*YZK(7)+2.*YZK(8))
        AYZ(1,3)=C23*(-2.*YZK(1)-2.*YZK(2)+2.*YZK(3)+2.*YZK(4)-
     *           YZK(5)-YZK(6)+YZK(7)+YZK(8))
        AYZ(1,4)=C23*(-6.*YZK(1)-2.*YZK(2)+2.*YZK(3)+6.*YZK(4)-
     *           3.*YZK(5)-YZK(6)+YZK(7)+3.*YZK(8))
        AYZ(1,5)=C23*(-6.*YZK(1)-2.*YZK(2)-YZK(3)-3.*YZK(4)+6.*YZK(5)+
     *           2.*YZK(6)+YZK(7)+3.*YZK(8))
        AYZ(1,6)=C23*(-2.*YZK(1)-2.*YZK(2)-YZK(3)-YZK(4)+2.*YZK(5)+
     *           2.*YZK(6)+YZK(7)+YZK(8))
        AYZ(1,7)=-C23*(4.*YZK(1)+4.*YZK(2)+5.*YZK(3)+5.*YZK(4)+
     *           5.*YZK(5)+5.*YZK(6)+4.*YZK(7)+4.*YZK(8))
        AYZ(1,8)=-C23*(12.*YZK(1)+4.*YZK(2)+5.*YZK(3)+15.*YZK(4)+
     *           15.*YZK(5)+5.*YZK(6)+4.*YZK(7)+12.*YZK(8))
        AYZ(2,2)=C23*(8.*YZK(1)+24.*YZK(2)+12.*YZK(3)+4.*YZK(4)+
     *           4.*YZK(5)+12.*YZK(6)+6.*YZK(7)+2.*YZK(8))
        AYZ(2,3)=C23*(-2.*YZK(1)-6.*YZK(2)+6.*YZK(3)+2.*YZK(4)-YZK(5)-
     *           3.*YZK(6)+3.*YZK(7)+YZK(8))
        AYZ(2,4)=AYZ(1,3)
        AYZ(2,5)=AYZ(1,6)
        AYZ(2,6)=C23*(-2.*YZK(1)-6.*YZK(2)-3.*YZK(3)-YZK(4)+2.*YZK(5)+
     *           6.*YZK(6)+3.*YZK(7)+YZK(8))
        AYZ(2,7)=-C23*(4.*YZK(1)+12.*YZK(2)+15.*YZK(3)+5.*YZK(4)+
     *           5.*YZK(5)+15.*YZK(6)+12.*YZK(7)+4.*YZK(8))
        AYZ(2,8)=AYZ(1,7)
        AYZ(3,3)=-C23*(4.*YZK(1)+12.*YZK(2)+24.*YZK(3)+8.*YZK(4)+
     *           2.*YZK(5)+6.*YZK(6)+12.*YZK(7)+4.*YZK(8))
        AYZ(3,4)=-C23*(4.*YZK(1)+4.*YZK(2)+8.*YZK(3)+8.*YZK(4)+
     *           2.*YZK(5)+2.*YZK(6)+4.*YZK(7)+4.*YZK(8))
        AYZ(3,5)=C23*(5.*YZK(1)+5.*YZK(2)+4.*YZK(3)+4.*YZK(4)+4.*YZK(5)+
     *           4.*YZK(6)+5.*YZK(7)+5.*YZK(8))
        AYZ(3,6)=C23*(5.*YZK(1)+15.*YZK(2)+12.*YZK(3)+4.*YZK(4)+
     *           4.*YZK(5)+12.*YZK(6)+15.*YZK(7)+5.*YZK(8))
        AYZ(3,7)=C23*(YZK(1)+3.*YZK(2)+6.*YZK(3)+2.*YZK(4)-YZK(5)-
     *           3.*YZK(6)-6.*YZK(7)-2.*YZK(8))
        AYZ(3,8)=C23*(YZK(1)+YZK(2)+2.*YZK(3)+2.*YZK(4)-YZK(5)-YZK(6)-
     *           2.*YZK(7)-2.*YZK(8))
        AYZ(4,4)=-C23*(12.*YZK(1)+4.*YZK(2)+8.*YZK(3)+24.*YZK(4)+
     *           6.*YZK(5)+2.*YZK(6)+4.*YZK(7)+12.*YZK(8))
        AYZ(4,5)=C23*(15.*YZK(1)+5.*YZK(2)+4.*YZK(3)+12.*YZK(4)+
     *           12.*YZK(5)+4.*YZK(6)+5.*YZK(7)+15.*YZK(8))
        AYZ(4,6)=AYZ(3,5)
        AYZ(4,7)=AYZ(3,8)
        AYZ(4,8)=C23*(3.*YZK(1)+YZK(2)+2.*YZK(3)+6.*YZK(4)-3.*YZK(5)-
     *           YZK(6)-2.*YZK(7)-6.*YZK(8))
        AYZ(5,5)=-C23*(12.*YZK(1)+4.*YZK(2)+2.*YZK(3)+6.*YZK(4)+
     *           24.*YZK(5)+8.*YZK(6)+4.*YZK(7)+12.*YZK(8))
        AYZ(5,6)=-C23*(4.*YZK(1)+4.*YZK(2)+2.*YZK(3)+2.*YZK(4)+
     *           8.*YZK(5)+8.*YZK(6)+4.*YZK(7)+4.*YZK(8))
        AYZ(5,7)=C23*(YZK(1)+YZK(2)-YZK(3)-YZK(4)+2.*YZK(5)+2.*YZK(6)-
     *           2.*YZK(7)-2.*YZK(8))
        AYZ(5,8)=C23*(3.*YZK(1)+YZK(2)-YZK(3)-3.*YZK(4)+6.*YZK(5)+
     *           2.*YZK(6)-2.*YZK(7)-6.*YZK(8))
        AYZ(6,6)=-C23*(4.*YZK(1)+12.*YZK(2)+6.*YZK(3)+2.*YZK(4)+
     *           8.*YZK(5)+24.*YZK(6)+12.*YZK(7)+4.*YZK(8))
        AYZ(6,7)=C23*(YZK(1)+3.*YZK(2)-3.*YZK(3)-YZK(4)+2.*YZK(5)+
     *           6.*YZK(6)-6.*YZK(7)-2.*YZK(8))
        AYZ(6,8)=AYZ(5,7)
        AYZ(7,7)=C23*(2.*YZK(1)+6.*YZK(2)+12.*YZK(3)+4.*YZK(4)+
     *           4.*YZK(5)+12.*YZK(6)+24.*YZK(7)+8.*YZK(8))
        AYZ(7,8)=C23*(2.*YZK(1)+2.*YZK(2)+4.*YZK(3)+4.*YZK(4)+4.*YZK(5)+
     *           4.*YZK(6)+8.*YZK(7)+8.*YZK(8))
        AYZ(8,8)=C23*(6.*YZK(1)+2.*YZK(2)+4.*YZK(3)+12.*YZK(4)+
     *           12.*YZK(5)+4.*YZK(6)+8.*YZK(7)+24.*YZK(8))
        AZZ(1,1)=C33*(9.*ZZK(1)+3.*ZZK(2)+3.*ZZK(3)+9.*ZZK(4)+3.*ZZK(5)+
     *           ZZK(6)+ZZK(7)+3.*ZZK(8))
        AZZ(1,2)=C33*(3.*ZZK(1)+3.*ZZK(2)+3.*ZZK(3)+3.*ZZK(4)+ZZK(5)+
     *           ZZK(6)+ZZK(7)+ZZK(8))
        AZZ(1,3)=-AZZ(1,2)
        AZZ(1,4)=-AZZ(1,1)
        AZZ(1,5)=C33*(3.*ZZK(1)+ZZK(2)+ZZK(3)+3.*ZZK(4)+3.*ZZK(5)+
     *           ZZK(6)+ZZK(7)+3.*ZZK(8))
        AZZ(1,6)=C33*(ZZK(1)+ZZK(2)+ZZK(3)+ZZK(4)+ZZK(5)+ZZK(6)+ZZK(7)+
     *           ZZK(8))
        AZZ(1,7)=-AZZ(1,6)
        AZZ(1,8)=-AZZ(1,5)
        AZZ(2,2)=C33*(3.*ZZK(1)+9.*ZZK(2)+9.*ZZK(3)+3.*ZZK(4)+ZZK(5)+
     *           3.*ZZK(6)+3.*ZZK(7)+ZZK(8))
        AZZ(2,3)=-AZZ(2,2)
        AZZ(2,4)=AZZ(1,3)
        AZZ(2,5)=AZZ(1,6)
        AZZ(2,6)=C33*(ZZK(1)+3.*ZZK(2)+3.*ZZK(3)+ZZK(4)+ZZK(5)+
     *           3.*ZZK(6)+3.*ZZK(7)+ZZK(8))
        AZZ(2,7)=-AZZ(2,6)
        AZZ(2,8)=AZZ(1,7)
        AZZ(3,3)=AZZ(2,2)
        AZZ(3,4)=AZZ(1,2)
        AZZ(3,5)=AZZ(2,8)
        AZZ(3,6)=AZZ(2,7)
        AZZ(3,7)=AZZ(2,6)
        AZZ(3,8)=AZZ(2,5)
        AZZ(4,4)=AZZ(1,1)
        AZZ(4,5)=AZZ(1,8)
        AZZ(4,6)=AZZ(1,7)
        AZZ(4,7)=AZZ(1,6)
        AZZ(4,8)=AZZ(1,5)
        AZZ(5,5)=C33*(3.*ZZK(1)+ZZK(2)+ZZK(3)+3.*ZZK(4)+9.*ZZK(5)+
     *           3.*ZZK(6)+3.*ZZK(7)+9.*ZZK(8))
        AZZ(5,6)=C33*(ZZK(1)+ZZK(2)+ZZK(3)+ZZK(4)+3.*ZZK(5)+3.*ZZK(6)+
     *           3.*ZZK(7)+3.*ZZK(8))
        AZZ(5,7)=-AZZ(5,6)
        AZZ(5,8)=-AZZ(5,5)
        AZZ(6,6)=C33*(ZZK(1)+3.*ZZK(2)+3.*ZZK(3)+ZZK(4)+3.*ZZK(5)+
     *           9.*ZZK(6)+9.*ZZK(7)+3.*ZZK(8))
        AZZ(6,7)=-AZZ(6,6)
        AZZ(6,8)=AZZ(5,7)
        AZZ(7,7)=AZZ(6,6)
        AZZ(7,8)=AZZ(5,6)
        AZZ(8,8)=AZZ(5,5)
        DO 220 I=1,8
        DO 220 J=I,8
 220    AXX(I,J)=AXX(I,J)+AXY(I,J)+AXZ(I,J)+AYY(I,J)+AYZ(I,J)+AZZ(I,J)
      ENDIF  
      DO 240 I=2,NUS
      DO 240 J=1,I-1
 240  AXX(I,J)=AXX(J,I)
C---- construct element RHS and LHS (ER & EL) matrices
C----      steady state flow    ----
 18   CONTINUE
      DO 270 I=1,NUS
      DO 270 J=1,NUS
c      ER(I)=ER(I)-XI2*AXX(I,J)*P1(NG(J))
c      EL(I,J)=EL(I,J)+XI1*AXX(I,J)
         el(i,j)=axx(i,j)
c      print*,'diffusion part',axx(i,j)
 270  AXX(I,J)=0.

      IF(KSTDY.EQ.1) GO TO 19
C---- transient flow -----
      IF(NUS.EQ.4) THEN
C----   formulate the Bij matrix for tetrahedron element (stored in A)
C----   using a lumped scheme 
        if (lump .eq. 1) then
	      CB=VOL/20.0/dt
	      AXX(1,1)=CB*(2.*CG(1)+CG(2)+CG(3)+CG(4))
	      AXX(2,2)=CB*(CG(1)+2.*CG(2)+CG(3)+CG(4))
            AXX(3,3)=CB*(CG(1)+CG(2)+2.*CG(3)+CG(4))
            AXX(4,4)=CB*(CG(1)+CG(2)+CG(3)+2.*CG(4))
            IF(IWET.EQ.1) THEN		!saturated flow
			  CB=VOL*SS(M)/4.0/dt     
			  AXX(1,1)=AXX(1,1)+CB
			  AXX(2,2)=AXX(2,2)+CB
			  AXX(3,3)=AXX(3,3)+CB
			  AXX(4,4)=AXX(4,4)+CB
             ENDIF
		ELSE   !consistent scheme added by Junfeng
			CB=VOL/120.0/dt
			AXX(1,1)=CB*(6.*CG(1)+2.*CG(2)+2.*CG(3)+2.*CG(4))
			AXX(1,2)=CB*(2.*CG(1)+2.*CG(2)+1.*CG(3)+1.*CG(4))
			AXX(1,3)=CB*(2.*CG(1)+1.*CG(2)+2.*CG(3)+1.*CG(4))
			AXX(1,4)=CB*(2.*CG(1)+1.*CG(2)+1.*CG(3)+2.*CG(4))
			AXX(2,2)=CB*(2.*CG(1)+6.*CG(2)+2.*CG(3)+2.*CG(4))
			AXX(2,3)=CB*(1.*CG(1)+2.*CG(2)+2.*CG(3)+1.*CG(4))
			AXX(2,4)=CB*(1.*CG(1)+2.*CG(2)+1.*CG(3)+2.*CG(4))
			AXX(3,3)=CB*(2.*CG(1)+2.*CG(2)+6.*CG(3)+2.*CG(4))
			AXX(3,4)=CB*(1.*CG(1)+1.*CG(2)+2.*CG(3)+2.*CG(4))
			AXX(4,4)=CB*(2.*CG(1)+2.*CG(2)+2.*CG(3)+6.*CG(4))
			if (IWET .eq. 1) THEN
				CB=VOL/20.0/dt
				AXX(1,1)=AXX(1,1)+CB*2.0
				AXX(1,2)=AXX(1,2)+CB
				AXX(1,3)=AXX(1,3)+CB
				AXX(1,4)=AXX(1,4)+CB
				AXX(2,2)=AXX(2,2)+CB*2.0
				AXX(2,3)=AXX(2,3)+CB
				AXX(2,4)=AXX(2,4)+CB
				AXX(3,3)=AXX(3,3)+CB*2.0
				AXX(3,4)=AXX(3,4)+CB
				AXX(4,4)=AXX(4,4)+CB*2.0
			endif
			DO  I=2,NUS
				DO  J=1,I-1
					 AXX(I,J)=AXX(J,I)
				enddo
			enddo
		endif
C-------------------- END OF TETRAHEDRON ELEMENTS --------------------------
       ELSEIF(NUS.EQ.6) THEN         !TRIANGULAR ELEMENTS
C----   formulate the Bij matrix for triangular prism element (stored in A)
C----   using a lumped scheme
		if (LUMP .eq. 1) then !lumped scheme
          CB=AREA*W2/72./DT
          AXX(1,1)=CB*(4.*CG(1)+2.*CG(2)+2.*CG(3)+2.*CG(4)+CG(5)+CG(6))
          AXX(2,2)=CB*(2.*CG(1)+4.*CG(2)+2.*CG(3)+CG(4)+2.*CG(5)+CG(6))
          AXX(3,3)=CB*(2.*CG(1)+2.*CG(2)+4.*CG(3)+CG(4)+CG(5)+2.*CG(6))
          AXX(4,4)=CB*(2.*CG(1)+CG(2)+CG(3)+4.*CG(4)+2.*CG(5)+2.*CG(6))
          AXX(5,5)=CB*(CG(1)+2.*CG(2)+CG(3)+2.*CG(4)+4.*CG(5)+2.*CG(6))
          AXX(6,6)=CB*(CG(1)+CG(2)+2.*CG(3)+2.*CG(4)+2.*CG(5)+4.*CG(6))

          IF(IWET.EQ.1) THEN		!saturated flow
            CB=AREA*SS(M)*W2/6./DT
            AXX(1,1)=AXX(1,1)+CB
            AXX(2,2)=AXX(2,2)+CB
            AXX(3,3)=AXX(3,3)+CB
            AXX(4,4)=AXX(4,4)+CB
            AXX(5,5)=AXX(5,5)+CB
            AXX(6,6)=AXX(6,6)+CB
          ENDIF
	   else
	   write(*,*) 'consistant scheme for prism elements not ready'
	   stop 
	  endif

      ELSE   !rectangular element
C----   formulate the Bij matrix for rectangular element (stored in A)
        IF(LUMP.EQ.1) THEN
          CB=VOL/216./DT
          AXX(1,1)=CB*(8.*CG(1)+4.*CG(2)+2.*CG(3)+4.*CG(4)+4.*CG(5)+
     *             2.*CG(6)+CG(7)+2.*CG(8))
          AXX(2,2)=CB*(4.*CG(1)+8.*CG(2)+4.*CG(3)+2.*CG(4)+2.*CG(5)+
     *             4.*CG(6)+2.*CG(7)+CG(8))
          AXX(3,3)=CB*(2.*CG(1)+4.*CG(2)+8.*CG(3)+4.*CG(4)+CG(5)+
     *             2.*CG(6)+4.*CG(7)+2.*CG(8))
          AXX(4,4)=CB*(4.*CG(1)+2.*CG(2)+4.*CG(3)+8.*CG(4)+2.*CG(5)+
     *             CG(6)+2.*CG(7)+4.*CG(8))
          AXX(5,5)=CB*(4.*CG(1)+2.*CG(2)+CG(3)+2.*CG(4)+8.*CG(5)+
     *             4.*CG(6)+2.*CG(7)+4.*CG(8))
          AXX(6,6)=CB*(2.*CG(1)+4.*CG(2)+2.*CG(3)+CG(4)+4.*CG(5)+
     *             8.*CG(6)+4.*CG(7)+2.*CG(8))
          AXX(7,7)=CB*(CG(1)+2.*CG(2)+4.*CG(3)+2.*CG(4)+2.*CG(5)+
     *             4.*CG(6)+8.*CG(7)+4.*CG(8))
          AXX(8,8)=CB*(2.*CG(1)+CG(2)+2.*CG(3)+4.*CG(4)+4.*CG(5)+
     *             2.*CG(6)+4.*CG(7)+8.*CG(8))
          IF(IWET.EQ.1) THEN
            CB=VOL*SS(M)/8./DT
            AXX(1,1)=AXX(1,1)+CB
            AXX(2,2)=AXX(2,2)+CB
            AXX(3,3)=AXX(3,3)+CB
            AXX(4,4)=AXX(4,4)+CB
            AXX(5,5)=AXX(5,5)+CB
            AXX(6,6)=AXX(6,6)+CB
            AXX(7,7)=AXX(7,7)+CB
            AXX(8,8)=AXX(8,8)+CB
          ENDIF
        ELSE 
          CB=VOL/1728./DT
          AXX(1,1)=CB*(27.*CG(1)+9.*CG(2)+3.*CG(3)+9.*CG(4)+9.*CG(5)+
     *             3.*CG(6)+CG(7)+3.*CG(8))
          AXX(1,2)=CB*(9.*CG(1)+9.*CG(2)+3.*CG(3)+3.*CG(4)+3.*CG(5)+
     *             3.*CG(6)+CG(7)+CG(8))
          AXX(1,3)=CB*(3.*CG(1)+3.*CG(2)+3.*CG(3)+3.*CG(4)+CG(5)+CG(6)+
     *             CG(7)+CG(8))
          AXX(1,4)=CB*(9.*CG(1)+3.*CG(2)+3.*CG(3)+9.*CG(4)+3.*CG(5)+
     *             CG(6)+CG(7)+3.*CG(8))
          AXX(1,5)=CB*(9.*CG(1)+3.*CG(2)+CG(3)+3.*CG(4)+9.*CG(5)+
     *             3.*CG(6)+CG(7)+3.*CG(8))
          AXX(1,6)=CB*(3.*CG(1)+3.*CG(2)+CG(3)+CG(4)+3.*CG(5)+3.*CG(6)+
     *             CG(7)+CG(8))
          AXX(1,7)=CB*(CG(1)+CG(2)+CG(3)+CG(4)+CG(5)+CG(6)+CG(7)+CG(8))
          AXX(1,8)=CB*(3.*CG(1)+CG(2)+CG(3)+3.*CG(4)+3.*CG(5)+CG(6)+
     *             CG(7)+3.*CG(8))
          AXX(2,2)=CB*(9.*CG(1)+27.*CG(2)+9.*CG(3)+3.*CG(4)+3.*CG(5)+
     *             9.*CG(6)+3.*CG(7)+CG(8))
          AXX(2,3)=CB*(3.*CG(1)+9.*CG(2)+9.*CG(3)+3.*CG(4)+CG(5)+
     *             3.*CG(6)+3.*CG(7)+CG(8))
          AXX(2,4)=AXX(1,3)
          AXX(2,5)=AXX(1,6)
          AXX(2,6)=CB*(3.*CG(1)+9.*CG(2)+3.*CG(3)+CG(4)+3.*CG(5)+
     *             9.*CG(6)+3.*CG(7)+CG(8))
          AXX(2,7)=CB*(CG(1)+3.*CG(2)+3.*CG(3)+CG(4)+CG(5)+3.*CG(6)+
     *             3.*CG(7)+CG(8))
          AXX(2,8)=AXX(1,7)
          AXX(3,3)=CB*(3.*CG(1)+9.*CG(2)+27.*CG(3)+9.*CG(4)+CG(5)+
     *             3.*CG(6)+9.*CG(7)+3.*CG(8))
          AXX(3,4)=CB*(3.*CG(1)+3.*CG(2)+9.*CG(3)+9.*CG(4)+CG(5)+CG(6)+
     *             3.*CG(7)+3.*CG(8))
          AXX(3,5)=AXX(1,7)
          AXX(3,6)=AXX(2,7)
          AXX(3,7)=CB*(CG(1)+3.*CG(2)+9.*CG(3)+3.*CG(4)+CG(5)+3.*CG(6)+
     *             9.*CG(7)+3.*CG(8))
          AXX(3,8)=CB*(CG(1)+CG(2)+3.*CG(3)+3.*CG(4)+CG(5)+CG(6)+
     *             3.*CG(7)+3.*CG(8))
          AXX(4,4)=CB*(9.*CG(1)+3.*CG(2)+9.*CG(3)+27.*CG(4)+3.*CG(5)+
     *             CG(6)+3.*CG(7)+9.*CG(8))
          AXX(4,5)=AXX(1,8)
          AXX(4,6)=AXX(1,7)
          AXX(4,7)=AXX(3,8)
          AXX(4,8)=CB*(3.*CG(1)+CG(2)+3.*CG(3)+9.*CG(4)+3.*CG(5)+CG(6)+
     *             3.*CG(7)+9.*CG(8))
          AXX(5,5)=CB*(9.*CG(1)+3.*CG(2)+CG(3)+3.*CG(4)+27.*CG(5)+
     *             9.*CG(6)+3.*CG(7)+9.*CG(8))
          AXX(5,6)=CB*(3.*CG(1)+3.*CG(2)+CG(3)+CG(4)+9.*CG(5)+9.*CG(6)+
     *             3.*CG(7)+3.*CG(8))
          AXX(5,7)=CB*(CG(1)+CG(2)+CG(3)+CG(4)+3.*CG(5)+3.*CG(6)+
     *             3.*CG(7)+3.*CG(8))
          AXX(5,8)=CB*(3.*CG(1)+CG(2)+CG(3)+3.*CG(4)+9.*CG(5)+3.*CG(6)+
     *             3.*CG(7)+9.*CG(8))
          AXX(6,6)=CB*(3.*CG(1)+9.*CG(2)+3.*CG(3)+CG(4)+9.*CG(5)+
     *             27.*CG(6)+9.*CG(7)+3.*CG(8))
          AXX(6,7)=CB*(CG(1)+3.*CG(2)+3.*CG(3)+CG(4)+3.*CG(5)+9.*CG(6)+
     *             9.*CG(7)+3.*CG(8))
          AXX(6,8)=AXX(5,7)
          AXX(7,7)=CB*(CG(1)+3.*CG(2)+9.*CG(3)+3.*CG(4)+3.*CG(5)+
     *             9.*CG(6)+27.*CG(7)+9.*CG(8))
          AXX(7,8)=CB*(CG(1)+CG(2)+3.*CG(3)+3.*CG(4)+3.*CG(5)+3.*CG(6)+
     *             9.*CG(7)+9.*CG(8))
          AXX(8,8)=CB*(3.*CG(1)+CG(2)+3.*CG(3)+9.*CG(4)+9.*CG(5)+
     *             3.*CG(6)+9.*CG(7)+27.*CG(8))
          IF(IWET.EQ.1) THEN
            CB=VOL*SS(M)/216./DT
            C2=2.*CB
            C4=4.*CB
            C8=8.*CB
            AXX(1,1)=AXX(1,1)+C8
            AXX(1,2)=AXX(1,2)+C4
            AXX(1,3)=AXX(1,3)+C2
            AXX(1,4)=AXX(1,4)+C4
            AXX(1,5)=AXX(1,5)+C4
            AXX(1,6)=AXX(1,6)+C2
            AXX(1,7)=AXX(1,7)+CB
            AXX(1,8)=AXX(1,8)+C2
            AXX(2,2)=AXX(2,2)+C8
            AXX(2,3)=AXX(2,3)+C4
            AXX(2,4)=AXX(2,4)+C2
            AXX(2,5)=AXX(2,5)+C2
            AXX(2,6)=AXX(2,6)+C4
            AXX(2,7)=AXX(2,7)+C2
            AXX(2,8)=AXX(2,8)+CB
            AXX(3,3)=AXX(3,3)+C8
            AXX(3,4)=AXX(3,4)+C4
            AXX(3,5)=AXX(3,5)+CB
            AXX(3,6)=AXX(3,6)+C2
            AXX(3,7)=AXX(3,7)+C4
            AXX(3,8)=AXX(3,8)+C2
            AXX(4,4)=AXX(4,4)+C8
            AXX(4,5)=AXX(4,5)+C2
            AXX(4,6)=AXX(4,6)+CB
            AXX(4,7)=AXX(4,7)+C2
            AXX(4,8)=AXX(4,8)+C4
            AXX(5,5)=AXX(5,5)+C8
            AXX(5,6)=AXX(5,6)+C4
            AXX(5,7)=AXX(5,7)+C2
            AXX(5,8)=AXX(5,8)+C4
            AXX(6,6)=AXX(6,6)+C8
            AXX(6,7)=AXX(6,7)+C4
            AXX(6,8)=AXX(6,8)+C2
            AXX(7,7)=AXX(7,7)+C8
            AXX(7,8)=AXX(7,8)+C4
            AXX(8,8)=AXX(8,8)+C8
          ENDIF
        ENDIF
      ENDIF
      DO 280 I=2,NUS
      DO 280 J=1,I-1
 280  AXX(I,J)=AXX(J,I)
C---- construct element matrices
      DO 290 I=1,NUS
      DO 290 J=1,NUS
         er(i)=er(i)+axx(i,j)*p1(ng(j))
 290     el(i,j)=el(i,j)+axx(i,j)
C---- assemble the element matrix into global Left and Right matrices
  19  DO 300 I=1,NUS
      IN=NG(I)
      DO 310 J=1,NUS
      JN=NG(J)
      DO 320 K=1,NT(IN)
      IF(NCONCT(IN,K).EQ.JN) THEN
        CL(IN,K)=CL(IN,K)+EL(I,J)
c        write(69,*)in,k,cl(in,k)
        GO TO 310
      ENDIF
 320  CONTINUE
 310  CONTINUE
 300  CR(IN)=CR(IN)+ER(I)
 30   CONTINUE


      RETURN
      END
C***********************************************************************
C-- This subroutine adds adjoint source term for adjoint equation
C***********************************************************************
      SUBROUTINE AdjointSource3D(dt,Gr,Kstdy,Nelem,Nnode,Nodmat,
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
          !nus=4
          !if(Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0) nus=3
          
          !do k=1,nus
! May have bug when observation well is on the right and upper boundaries. yu-li 2015.08.16
! Need to be fixed. yu-li 2015.08.16
!              if(nus==3) then
!                Gr(n)=Gr(nods)+60./ddt  
!              elseif(nus==4) then
              !Gr(n)=Gr(n)+1.*36./ddt
              Gr(n)=Gr(n)+1./ddt
!              endif
			!1./nus                     ! 144/4, 180/3
          !enddo
      endif
      
      return
      ENDSUBROUTINE
      