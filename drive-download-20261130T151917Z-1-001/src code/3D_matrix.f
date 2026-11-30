C**********************************************************************
C---- this subroutine forms the element flow matrices and assembles them
C---- consistent or lumped scheme can be used to evaluate B matrix
C----- Tetrahedron element is added by YTT,2005
C**********************************************************************

      SUBROUTINE MATRIX_3D(CC,CL,CR,DT,ICONV,IDS,KODE,KSTDY,LUMP,
     *  MBAND,NCONCT,NELEM,NELSRC,NNODE,NODMAT,NSRC,NT,P,P1,Q,QSRC,
     *  QTOT,X,XI1,XI2,Y,Z,ppp,itschm,qin,qout)
	use material     
      implicit none

      !REAL*8 CR,CL
      
      integer i,j,k,m,n,ii,jj
      integer nus
      integer KODE(NNODE),NODMAT(NELEM,9),NNODE,NELEM,MBAND,NSRC,
     & NCONCT(NNODE,MBAND),NELSRC(NSRC),NT(NNODE),NG(8)
      real*8 dt,QTOT,QIN,QOUT,ph,w1,w2,w3,XI1,XI2,vol,area
      real*8 CC(NELEM,3,3),CL(NNODE,MBAND),CR(NNODE),FLUX(NNODE),
     *  P(NNODE),P1(NNODE),Q(NNODE),QSRC(NSRC),X(NNODE),
     *  Y(NNODE),Z(NNODE),ppp(nnode)
	real*8 A(4),B(4),C(4),D(4),CXX(4,4),CXY(4,4),CXZ(4,4),CYY(4,4),
     *CYZ(4,4),CZZ(4,4)!TTY
      real*8 AXX(8,8),AXY(8,8),AXZ(8,8),AYY(8,8),AYZ(8,8),AZZ(8,8),
     * BI(3),CI(3),CG(8),ER(8),EL(8,8),F1(8),F2(8),F3(8),PG(8),
     * XXK(8),XYK(8),XZK(8),YYK(8),YZK(8),ZZK(8)
      real*8 pXXK(8),pXYK(8),pXZK(8),pYYK(8),pYZK(8),pZZK(8),
     * dk11(8),dk12(8),dk13(8),dk22(8),dk23(8),dk33(8),da(8,8),df(8,8),
     * dc(8),dp(8)
      real*8 xk,xcm,se
      
      integer iconv,itschm,iwet,lum,lump,IDS,IN,JN,NJ,KSTDY
      REAL*8 CB,CSTORE,storenow,storeprev,sum,wce
      real*8 xk13,xk23,xk33
      real*8 pk11,pk22,pk33,ppk11,ppk22,ppk33
      real*8 apsi,avgp
      real*8 AXX1,AXX2,AXX3,AXY1,AXY2,AXY3,AYY1,AYY2,AYY3
      real*8 PSI1111,PSI1112,PSI1113,PSI1122,PSI1123,PSI1133,
     &       PSI1211,PSI1212,PSI1213,PSI1222,PSI1223,PSI1233,
     &       PSI1311,PSI1312,PSI1313,PSI1322,PSI1323,PSI1333,
     &       PSI1411,PSI1412,PSI1413,PSI1422,PSI1423,PSI1433,
     &       PSI1511,PSI1512,PSI1513,PSI1522,PSI1523,PSI1533,
     &       PSI1611,PSI1612,PSI1613,PSI1622,PSI1623,PSI1633,
     &       PSI1711,PSI1712,PSI1713,PSI1722,PSI1723,PSI1733,
     &       PSI1811,PSI1812,PSI1813,PSI1822,PSI1823,PSI1833
      real*8 PSI2111,PSI2112,PSI2113,PSI2122,PSI2123,PSI2133,
     &       PSI2211,PSI2212,PSI2213,PSI2222,PSI2223,PSI2233,
     &       PSI2311,PSI2312,PSI2313,PSI2322,PSI2323,PSI2333,
     &       PSI2411,PSI2412,PSI2413,PSI2422,PSI2423,PSI2433,
     &       PSI2511,PSI2512,PSI2513,PSI2522,PSI2523,PSI2533,
     &       PSI2611,PSI2612,PSI2613,PSI2622,PSI2623,PSI2633,
     &       PSI2711,PSI2712,PSI2713,PSI2722,PSI2723,PSI2733,
     &       PSI2811,PSI2812,PSI2813,PSI2822,PSI2823,PSI2833
      real*8 PSI3111,PSI3112,PSI3113,PSI3122,PSI3123,PSI3133,
     &       PSI3211,PSI3212,PSI3213,PSI3222,PSI3223,PSI3233,
     &       PSI3311,PSI3312,PSI3313,PSI3322,PSI3323,PSI3333,
     &       PSI3411,PSI3412,PSI3413,PSI3422,PSI3423,PSI3433,
     &       PSI3511,PSI3512,PSI3513,PSI3522,PSI3523,PSI3533,
     &       PSI3611,PSI3612,PSI3613,PSI3622,PSI3623,PSI3633,
     &       PSI3711,PSI3712,PSI3713,PSI3722,PSI3723,PSI3733,
     &       PSI3811,PSI3812,PSI3813,PSI3822,PSI3823,PSI3833
      real*8 PSI4111,PSI4112,PSI4113,PSI4122,PSI4123,PSI4133,
     &       PSI4211,PSI4212,PSI4213,PSI4222,PSI4223,PSI4233,
     &       PSI4311,PSI4312,PSI4313,PSI4322,PSI4323,PSI4333,
     &       PSI4411,PSI4412,PSI4413,PSI4422,PSI4423,PSI4433,
     &       PSI4511,PSI4512,PSI4513,PSI4522,PSI4523,PSI4533,
     &       PSI4611,PSI4612,PSI4613,PSI4622,PSI4623,PSI4633,
     &       PSI4711,PSI4712,PSI4713,PSI4722,PSI4723,PSI4733,
     &       PSI4811,PSI4812,PSI4813,PSI4822,PSI4823,PSI4833
      real*8 PSI5111,PSI5112,PSI5113,PSI5122,PSI5123,PSI5133,
     &       PSI5211,PSI5212,PSI5213,PSI5222,PSI5223,PSI5233,
     &       PSI5311,PSI5312,PSI5313,PSI5322,PSI5323,PSI5333,
     &       PSI5411,PSI5412,PSI5413,PSI5422,PSI5423,PSI5433,
     &       PSI5511,PSI5512,PSI5513,PSI5522,PSI5523,PSI5533,
     &       PSI5611,PSI5612,PSI5613,PSI5622,PSI5623,PSI5633,
     &       PSI5711,PSI5712,PSI5713,PSI5722,PSI5723,PSI5733,
     &       PSI5811,PSI5812,PSI5813,PSI5822,PSI5823,PSI5833
      real*8 PSI6111,PSI6112,PSI6113,PSI6122,PSI6123,PSI6133,
     &       PSI6211,PSI6212,PSI6213,PSI6222,PSI6223,PSI6233,
     &       PSI6311,PSI6312,PSI6313,PSI6322,PSI6323,PSI6333,
     &       PSI6411,PSI6412,PSI6413,PSI6422,PSI6423,PSI6433,
     &       PSI6511,PSI6512,PSI6513,PSI6522,PSI6523,PSI6533,
     &       PSI6611,PSI6612,PSI6613,PSI6622,PSI6623,PSI6633,
     &       PSI6711,PSI6712,PSI6713,PSI6722,PSI6723,PSI6733,
     &       PSI6811,PSI6812,PSI6813,PSI6822,PSI6823,PSI6833
      real*8 PSI7111,PSI7112,PSI7113,PSI7122,PSI7123,PSI7133,
     &       PSI7211,PSI7212,PSI7213,PSI7222,PSI7223,PSI7233,
     &       PSI7311,PSI7312,PSI7313,PSI7322,PSI7323,PSI7333,
     &       PSI7411,PSI7412,PSI7413,PSI7422,PSI7423,PSI7433,
     &       PSI7511,PSI7512,PSI7513,PSI7522,PSI7523,PSI7533,
     &       PSI7611,PSI7612,PSI7613,PSI7622,PSI7623,PSI7633,
     &       PSI7711,PSI7712,PSI7713,PSI7722,PSI7723,PSI7733,
     &       PSI7811,PSI7812,PSI7813,PSI7822,PSI7823,PSI7833
      real*8 PSI8111,PSI8112,PSI8113,PSI8122,PSI8123,PSI8133,
     &       PSI8211,PSI8212,PSI8213,PSI8222,PSI8223,PSI8233,
     &       PSI8311,PSI8312,PSI8313,PSI8322,PSI8323,PSI8333,
     &       PSI8411,PSI8412,PSI8413,PSI8422,PSI8423,PSI8433,
     &       PSI8511,PSI8512,PSI8513,PSI8522,PSI8523,PSI8533,
     &       PSI8611,PSI8612,PSI8613,PSI8622,PSI8623,PSI8633,
     &       PSI8711,PSI8712,PSI8713,PSI8722,PSI8723,PSI8733,
     &       PSI8811,PSI8812,PSI8813,PSI8822,PSI8823,PSI8833
      
      real*8 FXZ1,FXZ2,FYZ1,FYZ2
      real*8 C11,C12,C13,C22,C23,C33
      real*8 bpsi,cp,cpsi,ctr,delp,dpsi,pc

c      COMMON /MAT/ SATK(3,125000),SS(125000),POR(125000),
c     *       ALPHAK(3,125000),BETAK(3,125000),ALPHAT(125000),
c     *       BETAT(125000),WCS(125000),WCR(125000),IDM(125000),
c     *       DLONG(125000),DTR(125000),DMOL(125000),BULKD(125000)

c	write(*,*)'in subroutine MATRIX'
C---- initialize flux vector,right hand vector CR and LHS coeff. matrix CL
!      DO 10 I=1,NNODE
!      FLUX(I)=0.
! 10   CR(I)=0.							!CR  Global right-hand side matrix
!      DO 20 j=1,MBAND
!      DO 20 i=1,NNODE
! 20   CL(I,J)=0.							!CL  Global left-hand side matrix
      
      if(ICONV==1) FLUX(:)=0.
      CR(:)=0.							!CR  Global right-hand side matrix
      CL(:,:)=0.							!CL  Global left-hand side matrix

	Lum=lump                                  !add this to avoid warning

C-------------------------------------------------------------------
C    Main loop for calculation of element matrices starts here
C-------------------------------------------------------------------
      DO 30 N=1,NELEM
      M=NODMAT(N,9)
	!if (N >= 1000) then
	!	continue
	!endif
C---- determine if this is a rectangular or triangular prism element
      NUS=8
      !IF(NODMAT(N,7).EQ.0) NUS=6
      !IF(NODMAT(N,5).EQ.0) NUS=4  !ADDED BY TTY
      IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
      IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4  !ADDED BY TTY
C---- initialize ER(I) array --  CR element matrix
C----            EL(I,J) array --CL element matrix.
      DO I=1,NUS
C---- NG is the global node number
      NG(I)=NODMAT(N,I)
!	ER(I)=0.
!      F1(I)=0.
!      DO 40 J=1,NUS
! 40   EL(I,J)=0.
      enddo
	ER(:)=0.
      F1(:)=0.
      EL(:,:)=0.

c***********revised by ttyan*************
c***********exchange NG(2) and NG(3)****
      if(nus.eq.4) then
!	    temp=ng(2)
!	    ng(2)=ng(3)
!	    ng(3)=temp
	endif
c*********end of revision by ttyan***



C---- determine unsaturated variables for all cornor nodes
C     of an element
      IWET=0
	avgp=0.0
	do i=1,nus
		avgp=avgp+p(ng(i))
	enddo
	avgp=avgp/real(nus)
	if (avgp >= 0) IWET=1
c     write(99,*)'test1'
	DO 50 I=1,NUS						 !Loop over nodes of an element.
c	write(99,*)'test2'
      PG(I)=P(NG(I))
c	write(99,*)'test22'
c	write(99,*)'pg1234',pg(1),pg(2),pg(3),pg(4)
C---- determine the principal unsaturated conductivity PK11,PK22 and PK33
C     and the moisture capacity term C G(K)
      IF(PG(I).GE.0.) THEN
C---- if this node is saturated
        PK11=SATK(1,M)
        PK22=SATK(2,M)
        PK33=SATK(3,M)
        CG(I)=0.
!	   iwet=1     !!!!!ttyan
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
      ZZK(I)=PK11*CC(N,3,1)*CC(N,3,1)+PK22*CC(N,3,2)*CC(N,3,2)+
     *       PK33*CC(N,3,3)*CC(N,3,3)
     	!xyk(i) = 0.	!set zero avoid problems
     	!xzk(i) = 0.
     	!yzk(i) = 0.
	 
      IF(itschm.eq.2) then
C-----------------------------------------------------------------------------
C              Newton-Raphson
C
C      If Newton-Raphson iteration scheme is to be used,
C      employ chord slope method to determine the derivatives.
C      determine the change in PSI from previous time level
C      p1 = pressure at previous time level
C-----------------------------------------------------------------------------
        dc(i)=0.0
        dk11(i)=0.0
        dk12(i)=0.0
        dk13(i)=0.0
        dk22(i)=0.0
        dk23(i)=0.0
        dk33(i)=0.0
        pc=p(ng(i))
        if(pc.ge.0.0) pc=0.
        ph=ppp(ng(i))		!ppp is the p at previous iteration
        if(ph.ge.0.0) ph=0.
        delp=pc-ph
        if(delp.eq.0.0) go to 50
        ppk11=xk(ph,m,1)
        ppk22=xk(ph,m,2)
        ppk33=xk(ph,m,3)
	  cp = xcm(ph,m)
C---- determine conductivity tensor of pressure head at previous iteration step
      pXXK(I)=pPK11*CC(N,1,1)*CC(N,1,1)+pPK22*CC(N,1,2)*CC(N,1,2)+
     *       pPK33*CC(N,1,3)*CC(N,1,3)
      pXYK(I)=pPK11*CC(N,1,1)*CC(N,2,1)+pPK22*CC(N,1,2)*CC(N,2,2)+
     *       pPK33*CC(N,1,3)*CC(N,2,3)
      pXZK(I)=pPK11*CC(N,3,1)*CC(N,1,1)+pPK22*CC(N,3,2)*CC(N,1,2)+
     *       pPK33*CC(N,3,3)*CC(N,1,3)
      pYYK(I)=pPK11*CC(N,2,1)*CC(N,2,1)+pPK22*CC(N,2,2)*CC(N,2,2)+
     *       pPK33*CC(N,2,3)*CC(N,2,3)
      pYZK(I)=pPK11*CC(N,2,1)*CC(N,3,1)+pPK22*CC(N,2,2)*CC(N,3,2)+
     *       pPK33*CC(N,2,3)*CC(N,3,3)
      pZZK(I)=pPK11*CC(N,3,1)*CC(N,3,1)+pPK22*CC(N,3,2)*CC(N,3,2)+
     *       pPK33*CC(N,3,3)*CC(N,3,3)

     	  pxyk(i) = 0.
     	  pxzk(i) = 0.
     	  pyzk(i) = 0.
    
    	  dK11(i)=(xxk(i)-pxxk(i))/delp
        dK12(i)=(xyk(i)-pxyk(i))/delp
        dK13(i)=(xzk(i)-pxzk(i))/delp
        dK22(i)=(yyk(i)-pyyk(i))/delp
        dK23(i)=(yzk(i)-pyzk(i))/delp
        dK33(i)=(zzk(i)-pzzk(i))/delp
        dK12(i)=0.0     
        dK13(i)=0.0
        dK23(i)=0.0

	  dc(i)=(cg(i)-cp)/delp
        DP(i)=P(ng(i))-P1(ng(i))


      ENDIF
	
 50   CONTINUE									   !End of nodal loop



C################################################################
C                        ADDED BY TTY
      IF(NUS.EQ.4) THEN
C--------------------    TETRAHEDRON ELEMENTS --------------------------
C        compute element matrices for tetrahedron element
C----------------------------------------------------------------------
	call Tetraparameters(x,y,z,ng,a,b,c,d,vol,nnode)
C----   compute the elements of the coefficient matrix,Aij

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


        if(itschm.eq.2) then	! Newton-Raphson scheme is used.
C----------------------------------------------------------------------------
C                     Newton-Raphson Scheme
C     compute the derivative of aij wrt psi at each node of the element
C----------------------------------------------------------------------------
       ctr=1./144./VOL
	 apsi = ctr*(a(1)*pg(1)+a(2)*pg(2)+a(3)*pg(3)+a(4)*pg(4))
	 bpsi = ctr*(b(1)*pg(1)+b(2)*pg(2)+b(3)*pg(3)+b(4)*pg(4))
       cpsi = ctr*(c(1)*pg(1)+c(2)*pg(2)+c(3)*pg(3)+c(4)*pg(4))
       dpsi = ctr*(d(1)*pg(1)+d(2)*pg(2)+d(3)*pg(3)+d(4)*pg(4))
       do 601 i=1,4
	   do 602 j=1,4
	      da(i,j)=b(i)*bpsi*dk11(j)+(b(i)*cpsi+c(i)*bpsi)*dk12(j)+
     *              (b(i)*dpsi+d(i)*bpsi)*dk13(j)+c(i)*cpsi*dk22(j)+
     *              (c(i)*dpsi+d(i)*cpsi)*dk23(j)+d(i)*dpsi*dk33(j)
602   continue
601   continue
      endif    

C-----------------------------End of Newton-Raphson---------------------

C----   compute the gravity term Fij   
        
	  XK13=XZK(1)+XZK(2)+XZK(3)+XZK(4)
        XK23=YZK(1)+YZK(2)+YZK(3)+YZK(4)
	  XK33=ZZK(1)+ZZK(2)+ZZK(3)+ZZK(4)
	DO 603 I=1,4
        f1(i)=(1./24.)*(B(I)*XK13+C(I)*XK23+D(I)*XK33)
 603   CONTINUE

C---------------------------------Newton-Raphson Scheme--------------------
       if(itschm.EQ.2) then
C--   compute the derivative of fij wrt psi at each node of the element
      do 604 i=1,4
	do 605 j=1,4
	df(i,j)=(1./24.)*(b(i)*dk13(j)+c(i)*dk23(j)+d(i)*dk33(j))
605   continue
604   continue
	
	
	endif    !End if for the NR
C---------------------End of Newton-Raphson Scheme------------------------





C       END OF CALCULATING MATRIX OF TETRAHEDRON ELEMENTS-BY TTY
C###############################################################





C----------------------------TRIANGULAR ELEMENTS--------------------------------
C                 compute element matrices for triangular element
C
C-------------------------------------------------------------------------------
	ELSEIF (nus. eq. 6 ) then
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

        if(itschm.EQ.2) then  !NR iteration
		b(1)=bi(1)
		b(2)=bi(2)
		b(3)=bi(3)
		c(1)=ci(1)
		c(2)=ci(2)
		c(3)=ci(3)
		psi1111=3.*b(1)*pg(1)+3.*b(2)*pg(2)+3.*b(3)*pg(3)+
     +		       b(1)*pg(4)+b(2)*pg(5)+b(3)*pg(6)
		psi1112=3.*c(1)*pg(1)+3.*c(2)*pg(2)+3.*c(3)*pg(3)+
     +		       c(1)*pg(4)+c(2)*pg(5)+c(3)*pg(6)
	    psi1113=-2.*pg(1)-pg(2)-pg(3)+2.*pg(4)+pg(5)+pg(6)
		psi1133=6.*pg(1)+2.*pg(2)+2.*pg(3)-6.*pg(4)-2.*pg(5)-2.*pg(6)
		da(1,1)=c11*b(1)*dk11(1)*psi1111+c11*b(1)*dk12(1)*psi1112+ !xx and xy
     +            c12*b(1)*dk13(1)*psi1113+c11*c(1)*dk22(1)*psi1112+ !xz and yy
     +            c12*c(1)*dk23(1)*psi1113+c22*dk33(1)*psi1133 !yz and zz             

	    psi1211=psi1111
          psi1212=psi1112
		psi1213=-pg(1)-2.*pg(2)-pg(3)+pg(4)+2.*pg(5)+pg(6)
		psi1233=2.*pg(1)+2.*pg(2)+pg(3)-2.*pg(4)-2.*pg(5)-pg(6)
		da(1,2)=c11*b(1)*dk11(2)*psi1211+c11*b(1)*dk12(2)*psi1212+ !xx and xy
     +            c12*b(1)*dk13(2)*psi1213+c11*c(1)*dk22(2)*psi1212+ !xz and yy
     +            c12*c(1)*dk23(2)*psi1213+c22*dk33(2)*psi1233 !yz and zz             

	    psi1311=psi1111
          psi1312=psi1112
		psi1313=-pg(1)-pg(2)-2.*pg(3)+pg(4)+pg(5)+2.*pg(6)
		psi1333=2.*pg(1)+pg(2)+2.*pg(3)-2.*pg(4)-pg(5)-2.*pg(6)
		da(1,3)=c11*b(1)*dk11(3)*psi1311+c11*b(1)*dk12(3)*psi1312+ !xx and xy
     +            c12*b(1)*dk13(3)*psi1313+c11*c(1)*dk22(3)*psi1312+ !xz and yy
     +            c12*c(1)*dk23(3)*psi1313+c22*dk33(3)*psi1333 !yz and zz             

		psi1411=b(1)*pg(1)+b(2)*pg(2)+b(3)*pg(3)+
     +		       b(1)*pg(4)+b(2)*pg(5)+b(3)*pg(6)
		psi1412=c(1)*pg(1)+c(2)*pg(2)+c(3)*pg(3)+
     +		       c(1)*pg(4)+c(2)*pg(5)+c(3)*pg(6)
	    psi1413=-pg(1)-.5*pg(2)-.5*pg(3)+pg(4)+.5*pg(5)+.5*pg(6)
	    psi1433=psi1133
		da(1,4)=c11*b(1)*dk11(4)*psi1411+c11*b(1)*dk12(4)*psi1412+ !xx and xy
     +            c12*b(1)*dk13(4)*psi1413+c11*c(1)*dk22(4)*psi1412+ !xz and yy
     +            c12*c(1)*dk23(4)*psi1413+c22*dk33(4)*psi1433 !yz and zz             

		psi1511=psi1411
		psi1512=psi1412
	    psi1513=-.5*pg(1)-pg(2)-.5*pg(3)+.5*pg(4)+pg(5)+.5*pg(6)
	    psi1533=psi1233
		da(1,5)=c11*b(1)*dk11(5)*psi1511+c11*b(1)*dk12(5)*psi1512+ !xx and xy
     +            c12*b(1)*dk13(5)*psi1513+c11*c(1)*dk22(5)*psi1512+ !xz and yy
     +            c12*c(1)*dk23(5)*psi1513+c22*dk33(5)*psi1533 !yz and zz             

		psi1611=psi1411
		psi1612=psi1412
		psi1613=-.5*pg(1)-.5*pg(2)-pg(3)+.5*pg(4)+.5*pg(5)+pg(6)
	    psi1633=psi1333
		da(1,6)=c11*b(1)*dk11(6)*psi1611+c11*b(1)*dk12(6)*psi1612+ !xx and xy
     +            c12*b(1)*dk13(6)*psi1613+c11*c(1)*dk22(6)*psi1612+ !xz and yy
     +            c12*c(1)*dk23(6)*psi1613+c22*dk33(6)*psi1633 !yz and zz             

		psi2111=psi1111
		psi2112=psi1112
		psi2113=psi1113
		psi2133=psi1233
		da(2,1)=c11*b(2)*dk11(1)*psi2111+c11*b(2)*dk12(1)*psi2112+ !xx and xy
     +            c12*b(2)*dk13(1)*psi2113+c11*c(2)*dk22(1)*psi2112+ !xz and yy
     +            c12*c(2)*dk23(1)*psi2113+c22*dk33(1)*psi2133 !yz and zz             

		psi2211=psi1111
		psi2212=psi1112
          psi2213=psi1213
		psi2233=2.*pg(1)+6.*pg(2)+2.*pg(3)-2.*pg(4)-6.*pg(5)-2.*pg(6)
		da(2,2)=c11*b(2)*dk11(2)*psi2211+c11*b(2)*dk12(2)*psi2212+ !xx and xy
     +            c12*b(2)*dk13(2)*psi2213+c11*c(2)*dk22(2)*psi2212+ !xz and yy
     +            c12*c(2)*dk23(2)*psi2213+c22*dk33(2)*psi2233 !yz and zz             
          
		psi2311=psi1111
		psi2312=psi1112
		psi2313=psi1313
		psi2333=pg(1)+2.*pg(2)+2.*pg(3)-pg(4)-2.*pg(5)-2.*pg(6)    
		da(2,3)=c11*b(2)*dk11(3)*psi2311+c11*b(2)*dk12(3)*psi2312+ !xx and xy
     +            c12*b(2)*dk13(3)*psi2313+c11*c(2)*dk22(3)*psi2312+ !xz and yy
     +            c12*c(2)*dk23(3)*psi2313+c22*dk33(3)*psi2333 !yz and zz             
	   
		psi2411=psi1411
		psi2412=psi1412
	    psi2413=psi1413
		psi2433=psi2133
		da(2,4)=c11*b(2)*dk11(4)*psi2411+c11*b(2)*dk12(4)*psi2412+ !xx and xy
     +            c12*b(2)*dk13(4)*psi2413+c11*c(2)*dk22(4)*psi2412+ !xz and yy
     +            c12*c(2)*dk23(4)*psi2413+c22*dk33(4)*psi2433 !yz and zz             

		psi2511=psi2411
		psi2512=psi2412
	    psi2513=psi1513
		psi2533=psi2233
		da(2,5)=c11*b(2)*dk11(5)*psi2511+c11*b(2)*dk12(5)*psi2512+ !xx and xy
     +            c12*b(2)*dk13(5)*psi2513+c11*c(2)*dk22(5)*psi2512+ !xz and yy
     +            c12*c(2)*dk23(5)*psi2513+c22*dk33(5)*psi2533 !yz and zz             

		psi2611=psi2411
		psi2612=psi2412
		psi2613=psi1613
		psi2633=psi2333
		da(2,6)=c11*b(2)*dk11(6)*psi2611+c11*b(2)*dk12(6)*psi2612+ !xx and xy
     +            c12*b(2)*dk13(6)*psi2613+c11*c(2)*dk22(6)*psi2612+ !xz and yy
     +            c12*c(2)*dk23(6)*psi2613+c22*dk33(6)*psi2633 !yz and zz             

		psi3111=psi1111
		psi3112=psi1112
		psi3113=psi1113
		psi3133=psi1333
		da(3,1)=c11*b(3)*dk11(1)*psi3111+c11*b(3)*dk12(1)*psi3112+ !xx and xy
     +            c12*b(3)*dk13(1)*psi3113+c11*c(3)*dk22(1)*psi3112+ !xz and yy
     +            c12*c(3)*dk23(1)*psi3113+c22*dk33(1)*psi3133 !yz and zz             

		psi3211=psi1111
		psi3212=psi1112
		psi3213=psi1213
		psi3233=psi2333
		da(3,2)=c11*b(3)*dk11(2)*psi3211+c11*b(3)*dk12(2)*psi3212+ !xx and xy
     +            c12*b(3)*dk13(2)*psi3213+c11*c(3)*dk22(2)*psi3212+ !xz and yy
     +            c12*c(3)*dk23(2)*psi3213+c22*dk33(2)*psi3233 !yz and zz             

		psi3311=psi1111
		psi3312=psi1112
		psi3313=psi1313
		psi3333=2.*pg(1)+2.*pg(2)+6.*pg(3)-2.*pg(4)-2.*pg(5)-6.*pg(6)
		da(3,3)=c11*b(3)*dk11(3)*psi3311+c11*b(3)*dk12(3)*psi3312+ !xx and xy
     +            c12*b(3)*dk13(3)*psi3313+c11*c(3)*dk22(3)*psi3312+ !xz and yy
     +            c12*c(3)*dk23(3)*psi3213+c22*dk33(3)*psi3333 !yz and zz             

		psi3411=psi1411
		psi3412=psi1412
		psi3413=psi1413
		psi3433=psi3133
		da(3,4)=c11*b(3)*dk11(4)*psi3411+c11*b(3)*dk12(4)*psi3412+ !xx and xy
     +            c12*b(3)*dk13(4)*psi3413+c11*c(3)*dk22(4)*psi3412+ !xz and yy
     +            c12*c(3)*dk23(4)*psi3413+c22*dk33(4)*psi3433 !yz and zz             

		psi3511=psi3411
		psi3512=psi3412
		psi3513=psi1513
	    psi3533=psi3233
		da(3,5)=c11*b(3)*dk11(5)*psi3511+c11*b(3)*dk12(5)*psi3512+ !xx and xy
     +            c12*b(3)*dk13(5)*psi3513+c11*c(3)*dk22(5)*psi3512+ !xz and yy
     +            c12*c(3)*dk23(5)*psi3513+c22*dk33(5)*psi3533 !yz and zz             
		
		psi3611=psi3411
		psi3612=psi3412
		psi3613=psi1613
		psi3633=psi3333
		da(3,6)=c11*b(3)*dk11(6)*psi3611+c11*b(3)*dk12(6)*psi3612+ !xx and xy
     +            c12*b(3)*dk13(6)*psi3613+c11*c(3)*dk22(6)*psi3612+ !xz and yy
     +            c12*c(3)*dk23(6)*psi3613+c22*dk33(6)*psi3633 !yz and zz             


		psi4111=psi1411
		psi4112=psi1412
		psi4113=psi1413
		psi4133=-psi1133
		da(4,1)=c11*b(1)*dk11(1)*psi4111+c11*b(1)*dk12(1)*psi4112+ !xx and xy
     +            c12*b(1)*dk13(1)*psi4113+c11*c(1)*dk22(1)*psi4112+ !xz and yy
     +            c12*c(1)*dk23(1)*psi4113+c22*dk33(1)*psi4133 !yz and zz             

		psi4211=psi4111
		psi4212=psi4112
		psi4213=psi2413
		psi4233=-psi2433
		da(4,2)=c11*b(1)*dk11(2)*psi4211+c11*b(1)*dk12(2)*psi4212+ !xx and xy
     +            c12*b(1)*dk13(2)*psi4213+c11*c(1)*dk22(2)*psi4212+ !xz and yy
     +            c12*c(1)*dk23(2)*psi4213+c22*dk33(2)*psi4233 !yz and zz             

		psi4311=psi4111
		psi4312=psi4112
		psi4313=psi3413
		psi4333=-psi3433
		da(4,3)=c11*b(1)*dk11(3)*psi4311+c11*b(1)*dk12(3)*psi4312+ !xx and xy
     +            c12*b(1)*dk13(3)*psi4313+c11*c(1)*dk22(3)*psi4312+ !xz and yy
     +            c12*c(1)*dk23(3)*psi4313+c22*dk33(3)*psi4333 !yz and zz             

		psi4411=b(1)*pg(1)+b(2)*pg(2)+b(3)*pg(3)+
     +		     3.*b(1)*pg(4)+3.*b(2)*pg(5)+3.*b(3)*pg(6)
		psi4412=c(1)*pg(1)+c(2)*pg(2)+c(3)*pg(3)+
     +		     3.*c(1)*pg(4)+3.*c(2)*pg(5)+3.*c(3)*pg(6)
		psi4413=psi1113
		psi4433=-psi1133
		da(4,4)=c11*b(1)*dk11(4)*psi4411+c11*b(1)*dk12(4)*psi4412+ !xx and xy
     +            c12*b(1)*dk13(4)*psi4413+c11*c(1)*dk22(4)*psi4412+ !xz and yy
     +            c12*c(1)*dk23(4)*psi4413+c22*dk33(4)*psi4433 !yz and zz             

		psi4511=psi4411
		psi4512=psi4412
	    psi4513=psi1213
		psi4533=-psi1233
		da(4,5)=c11*b(1)*dk11(5)*psi4511+c11*b(1)*dk12(5)*psi4512+ !xx and xy
     +            c12*b(1)*dk13(5)*psi4513+c11*c(1)*dk22(5)*psi4512+ !xz and yy
     +            c12*c(1)*dk23(5)*psi4513+c22*dk33(5)*psi4533 !yz and zz             

		psi4611=psi4411
		psi4612=psi4412
		psi4613=psi1313
		psi4633=-psi1333
		da(4,6)=c11*b(1)*dk11(6)*psi4611+c11*b(1)*dk12(6)*psi4612+ !xx and xy
     +            c12*b(1)*dk13(6)*psi4613+c11*c(1)*dk22(6)*psi4612+ !xz and yy
     +            c12*c(1)*dk23(6)*psi4613+c22*dk33(6)*psi4633 !yz and zz             

		psi5111=psi1511
		psi5112=psi1512
		psi5113=psi1513
		psi5133=-psi1233
		da(5,1)=c11*b(2)*dk11(1)*psi5111+c11*b(2)*dk12(1)*psi5112+ !xx and xy
     +            c12*b(2)*dk13(1)*psi5113+c11*c(2)*dk22(1)*psi5112+ !xz and yy
     +            c12*c(2)*dk23(1)*psi5113+c22*dk33(1)*psi5133 !yz and zz  
     
		psi5211=psi2511
		psi5212=psi2512
		psi5213=psi2513
		psi5233=-psi2533
		da(5,2)=c11*b(2)*dk11(2)*psi5211+c11*b(2)*dk12(2)*psi5212+ !xx and xy
     +            c12*b(2)*dk13(2)*psi5213+c11*c(2)*dk22(2)*psi5212+ !xz and yy
     +            c12*c(2)*dk23(2)*psi5213+c22*dk33(2)*psi5233 !yz and zz  
                
		psi5311=psi3511
		psi5312=psi3512
		psi5313=psi3513
		psi5333=-psi3533
		da(5,3)=c11*b(2)*dk11(3)*psi5311+c11*b(2)*dk12(3)*psi5312+ !xx and xy
     +            c12*b(2)*dk13(3)*psi5313+c11*c(2)*dk22(3)*psi5312+ !xz and yy
     +            c12*c(2)*dk23(3)*psi5313+c22*dk33(3)*psi5333 !yz and zz  

		psi5411=psi4511
		psi5412=psi4512
		psi5413=psi1113
		psi5433=-psi2133
		da(5,4)=c11*b(2)*dk11(4)*psi5411+c11*b(2)*dk12(4)*psi5412+ !xx and xy
     +            c12*b(2)*dk13(4)*psi5413+c11*c(2)*dk22(4)*psi5412+ !xz and yy
     +            c12*c(2)*dk23(4)*psi5413+c22*dk33(4)*psi5433 !yz and zz  

		psi5511=psi5411
		psi5512=psi5412
		psi5513=psi1213
		psi5533=-psi2233
		da(5,5)=c11*b(2)*dk11(5)*psi5511+c11*b(2)*dk12(5)*psi5512+ !xx and xy
     +            c12*b(2)*dk13(5)*psi5513+c11*c(2)*dk22(5)*psi5512+ !xz and yy
     +            c12*c(2)*dk23(5)*psi5513+c22*dk33(5)*psi5533 !yz and zz  

		psi5611=psi5411
		psi5612=psi5412
		psi5613=psi1313
		psi5633=-psi2333
		da(5,6)=c11*b(2)*dk11(6)*psi5611+c11*b(2)*dk12(6)*psi5612+ !xx and xy
     +            c12*b(2)*dk13(6)*psi5613+c11*c(2)*dk22(6)*psi5612+ !xz and yy
     +            c12*c(2)*dk23(6)*psi5613+c22*dk33(6)*psi5633 !yz and zz  

		psi6111=psi1611
		psi6112=psi1612
		psi6113=psi1613
		psi6133=-psi1333
		da(6,1)=c11*b(3)*dk11(1)*psi6111+c11*b(3)*dk12(1)*psi6112+ !xx and xy
     +            c12*b(3)*dk13(1)*psi6113+c11*c(3)*dk22(1)*psi6112+ !xz and yy
     +            c12*c(3)*dk23(1)*psi6113+c22*dk33(1)*psi6133 !yz and zz  

		psi6211=psi2611
		psi6212=psi2612
		psi6213=psi2613
		psi6233=-psi2633
		da(6,2)=c11*b(3)*dk11(2)*psi6211+c11*b(3)*dk12(2)*psi6212+ !xx and xy
     +            c12*b(3)*dk13(2)*psi6213+c11*c(3)*dk22(2)*psi6212+ !xz and yy
     +            c12*c(3)*dk23(2)*psi6213+c22*dk33(2)*psi6233 !yz and zz  

		psi6311=psi3611
		psi6312=psi3612
		psi6313=psi3613
		psi6333=-psi3633
		da(6,3)=c11*b(3)*dk11(3)*psi6311+c11*b(3)*dk12(3)*psi6312+ !xx and xy
     +            c12*b(3)*dk13(3)*psi6313+c11*c(3)*dk22(3)*psi6312+ !xz and yy
     +            c12*c(3)*dk23(3)*psi6313+c22*dk33(4)*psi6333 !yz and zz  

		psi6411=psi4611
		psi6412=psi4612
		psi6413=psi1113
		psi6433=-psi3233
		da(6,4)=c11*b(3)*dk11(4)*psi6411+c11*b(3)*dk12(4)*psi6412+ !xx and xy
     +            c12*b(3)*dk13(4)*psi6413+c11*c(3)*dk22(4)*psi6412+ !xz and yy
     +            c12*c(3)*dk23(4)*psi6413+c22*dk33(4)*psi6433 !yz and zz  

		psi6511=psi5611
		psi6512=psi5612
		psi6513=psi1213
		psi6533=-psi3233
		da(6,5)=c11*b(3)*dk11(5)*psi6511+c11*b(3)*dk12(5)*psi6512+ !xx and xy
     +            c12*b(3)*dk13(5)*psi6513+c11*c(3)*dk22(5)*psi6512+ !xz and yy
     +            c12*c(3)*dk23(5)*psi6513+c22*dk33(5)*psi6533 !yz and zz  

		psi6611=psi6511
		psi6612=psi6512
		psi6613=psi1313
		psi6633=-psi3333
		da(6,6)=c11*b(3)*dk11(6)*psi6611+c11*b(3)*dk12(6)*psi6612+ !xx and xy
     +            c12*b(3)*dk13(6)*psi6613+c11*c(3)*dk22(6)*psi6612+ !xz and yy
     +            c12*c(3)*dk23(6)*psi6613+c22*dk33(6)*psi6633 !yz and zz  
	 endif

C----   compute the gravity term Fij 
        C13=W2/36.
        C23=AREA/24.
	  !terms for Kxz
        FXZ1=C13*(2.*XZK(1)+2.*XZK(2)+2.*XZK(3)+XZK(4)+XZK(5)+XZK(6))
        FXZ2=C13*(XZK(1)+XZK(2)+XZK(3)+2.*XZK(4)+2.*XZK(5)+2.*XZK(6))
        DO 180 I=1,3
        F1(I)=BI(I)*FXZ1
 180    F1(I+3)=BI(I)*FXZ2
	  !terms for Kyz
        FYZ1=C13*(2.*YZK(1)+2.*YZK(2)+2.*YZK(3)+YZK(4)+YZK(5)+YZK(6))
        FYZ2=C13*(YZK(1)+YZK(2)+YZK(3)+2.*YZK(4)+2.*YZK(5)+2.*YZK(6))
        DO 190 I=1,3
        F2(I)=CI(I)*FYZ1
 190    F2(I+3)=CI(I)*FYZ2
	  !terms for Kzz 
        F3(1)=-C23*(2.*ZZK(1)+ZZK(2)+ZZK(3)+2.*ZZK(4)+ZZK(5)+ZZK(6))
        F3(2)=-C23*(ZZK(1)+2.*ZZK(2)+ZZK(3)+ZZK(4)+2.*ZZK(5)+ZZK(6))
        F3(3)=-C23*(ZZK(1)+ZZK(2)+2.*ZZK(3)+ZZK(4)+ZZK(5)+2.*ZZK(6))
        F3(4)=-F3(1)
        F3(5)=-F3(2)
        F3(6)=-F3(3)
        DO 200 I=1,6
 200    F1(I)=F1(I)+F2(I)+F3(I)
        if(itschm.EQ.2) then  !NR iteration
		df(1,1)=2.0*C13*(BI(1)*dk13(1)+CI(1)*dk23(1))-2.0*C23*dk33(1)
		df(1,2)=2.0*C13*(BI(1)*dk13(2)+CI(1)*dk23(2))-C23*dk33(2)
		df(1,3)=2.0*C13*(BI(1)*dk13(3)+CI(1)*dk23(3))-C23*dk33(3)
		df(1,4)=C13*(BI(1)*dk13(4)+CI(1)*dk23(4))-2.0*C23*dk33(4)
		df(1,5)=C13*(BI(1)*dk13(5)+CI(1)*dk23(5))-C23*dk33(5)
		df(1,6)=C13*(BI(1)*dk13(6)+CI(1)*dk23(6))-C23*dk33(6)
		df(2,1)=2.0*C13*(BI(2)*dk13(1)+CI(2)*dk23(1))-C23*dk33(1)
		df(2,2)=2.0*C13*(BI(2)*dk13(2)+CI(2)*dk23(2))-2.0*C23*dk33(2)
		df(2,3)=2.0*C13*(BI(2)*dk13(3)+CI(2)*dk23(3))-C23*dk33(2)
		df(2,4)=C13*(BI(2)*dk13(4)+CI(2)*dk23(4))-C23*dk33(4)
		df(2,5)=C13*(BI(2)*dk13(5)+CI(2)*dk23(5))-2.0*C23*dk33(5)
		df(2,6)=C13*(BI(2)*dk13(6)+CI(2)*dk23(6))-C23*dk33(6)
		df(3,1)=2.0*C13*(BI(3)*dk13(1)+CI(3)*dk23(1))-C23*dk33(1)
		df(3,2)=2.0*C13*(BI(3)*dk13(2)+CI(3)*dk23(2))-C23*dk33(2)
		df(3,3)=2.0*C13*(BI(3)*dk13(3)+CI(3)*dk23(3))-2.0*C23*dk33(4)
		df(3,4)=C13*(BI(3)*dk13(4)+CI(3)*dk23(4))-C23*dk33(4)
		df(3,5)=C13*(BI(3)*dk13(5)+CI(3)*dk23(5))-C23*dk33(5)
		df(3,6)=C13*(BI(3)*dk13(6)+CI(3)*dk23(6))-2.0*C23*dk33(6)
		df(4,1)=C13*(BI(1)*dk13(1)+CI(1)*dk23(1))+2.0*C23*dk33(1)
		df(4,2)=C13*(BI(1)*dk13(2)+CI(1)*dk23(2))+C23*dk33(2)
		df(4,3)=C13*(BI(1)*dk13(3)+CI(1)*dk23(3))+C23*dk33(3)
		df(4,4)=2.0*C13*(BI(1)*dk13(4)+CI(1)*dk23(4))+2.0*C23*dk33(3)
		df(4,5)=2.0*C13*(BI(1)*dk13(5)+CI(1)*dk23(5))+C23*dk33(5)
		df(4,6)=2.0*C13*(BI(1)*dk13(6)+CI(1)*dk23(6))+C23*dk33(6)
		df(5,1)=C13*(BI(2)*dk13(1)+CI(2)*dk23(1))+C23*dk33(1)
		df(5,2)=C13*(BI(2)*dk13(2)+CI(2)*dk23(2))+2.0*C23*dk33(2)
		df(5,3)=C13*(BI(2)*dk13(3)+CI(2)*dk23(3))+C23*dk33(3)
		df(5,4)=2.0*C13*(BI(2)*dk13(4)+CI(2)*dk23(4))+C23*dk33(4)
		df(5,5)=2.0*C13*(BI(2)*dk13(5)+CI(2)*dk23(5))+2.0*C23*dk33(5)
		df(5,6)=2.0*C13*(BI(2)*dk13(6)+CI(2)*dk23(6))+C23*dk33(6)
		df(6,1)=C13*(BI(3)*dk13(1)+CI(3)*dk23(1))+C23*dk33(1)
		df(6,2)=C13*(BI(3)*dk13(2)+CI(3)*dk23(2))+C23*dk33(2)
		df(6,3)=C13*(BI(3)*dk13(3)+CI(3)*dk23(3))+2.*C23*dk33(3)
		df(6,4)=2.0*C13*(BI(3)*dk13(4)+CI(3)*dk23(4))+C23*dk33(4)
		df(6,5)=2.0*C13*(BI(3)*dk13(5)+CI(3)*dk23(5))+C23*dk33(5)
		df(6,6)=2.0*C13*(BI(3)*dk13(6)+CI(3)*dk23(6))+2.0*C23*dk33(6)

	  endif !end of NR iteration


!      ELSEIF(NUS.EQ.6) THEN
!        CI(1)=X(NG(3))-X(NG(2))
!        CI(2)=X(NG(1))-X(NG(3))
!        CI(3)=X(NG(2))-X(NG(1))
!        BI(1)=Z(NG(2))-Z(NG(3))
!        BI(2)=Z(NG(3))-Z(NG(1))
!        BI(3)=Z(NG(1))-Z(NG(2))
!        W2=Y(NG(4))-Y(NG(1))
!        AREA=.5*(CI(3)*BI(2)-CI(2)*BI(3))
C----   compute the elements of the coefficient matrix,Aij
!        C11=W2/AREA/144.
!        C12=1./72.
!        C22=AREA/W2/120.
!        AXX1=C11*(3.*XXK(1)+3.*XXK(2)+3.*XXK(3)+XXK(4)+XXK(5)+XXK(6))
!        AXX2=C11*(XXK(1)+XXK(2)+XXK(3)+XXK(4)+XXK(5)+XXK(6))
!        AXX3=C11*(XXK(1)+XXK(2)+XXK(3)+3.*XXK(4)+3.*XXK(5)+3.*XXK(6))
!        DO 60 I=1,3
!        DO 60 J=I,3
!        AXX(I,J)=BI(I)*BI(J)*AXX1
! 60     AXX(I+3,J+3)=BI(I)*BI(J)*AXX3
!        DO 70 I=1,3
!        DO 70 J=1,3
! 70     AXX(I,J+3)=BI(I)*BI(J)*AXX2
!        F1(1)=C12*(4.*XYK(1)+2.*XYK(2)+2.*XYK(3)+2.*XYK(4)+XYK(5)+
!     *        XYK(6))
!        F1(2)=C12*(2.*XYK(1)+4.*XYK(2)+2.*XYK(3)+XYK(4)+2.*XYK(5)+
!     *        XYK(6))
!        F1(3)=C12*(2.*XYK(1)+2.*XYK(2)+4.*XYK(3)+XYK(4)+XYK(5)+2.*
!     *        XYK(6))
!        F1(4)=C12*(2.*XYK(1)+XYK(2)+XYK(3)+4.*XYK(4)+2.*XYK(5)+2.*
!     *        XYK(6))
!        F1(5)=C12*(XYK(1)+2.*XYK(2)+XYK(3)+2.*XYK(4)+4.*XYK(5)+2.*
!     *        XYK(6))
!        F1(6)=C12*(XYK(1)+XYK(2)+2.*XYK(3)+2.*XYK(4)+2.*XYK(5)+4.*
!     *        XYK(6))
!        DO 80 I=1,3
!        DO 80 J=I,3
!        AXY(I,J)=-BI(I)*F1(J)-BI(J)*F1(I)
! 80     AXY(I+3,J+3)=BI(I)*F1(J+3)+BI(J)*F1(I+3)
!        DO 90 I=1,3
!        DO 90 J=1,3
! 90     AXY(I,J+3)=BI(I)*F1(J)-BI(J)*F1(I+3)
!        AXZ1=C11*(3.*XZK(1)+3.*XZK(2)+3.*XZK(3)+XZK(4)+XZK(5)+XZK(6))
!        AXZ2=C11*(XZK(1)+XZK(2)+XZK(3)+XZK(4)+XZK(5)+XZK(6))
!        AXZ3=C11*(XZK(1)+XZK(2)+XZK(3)+3.*XZK(4)+3.*XZK(5)+3.*XZK(6))
!        DO 100 I=1,3
!        DO 100 J=I,3
!        AXZ(I,J)=AXZ1*(BI(I)*CI(J)+BI(J)*CI(I))
! 100    AXZ(I+3,J+3)=AXZ3*(BI(I)*CI(J)+BI(J)*CI(I))
!        DO 110 I=1,3
!        DO 110 J=1,3
! 110    AXZ(I,J+3)=AXZ2*(BI(I)*CI(J)+BI(J)*CI(I))
!        AYY(1,1)=C22*(6.*YYK(1)+2.*YYK(2)+2.*YYK(3)+6.*YYK(4)+2.*YYK(5)+
!     *           2.*YYK(6))
!        AYY(1,2)=C22*(2.*YYK(1)+2.*YYK(2)+YYK(3)+2.*YYK(4)+2.*YYK(5)+
!     *           YYK(6))
!        AYY(1,3)=C22*(2.*YYK(1)+YYK(2)+2.*YYK(3)+2.*YYK(4)+YYK(5)+
!     *           2.*YYK(6))
!        AYY(2,2)=C22*(2.*YYK(1)+6.*YYK(2)+2.*YYK(3)+2.*YYK(4)+6.*YYK(5)+
!     *           2.*YYK(6))
!        AYY(2,3)=C22*(YYK(1)+2.*YYK(2)+2.*YYK(3)+YYK(4)+2.*YYK(5)+
!     *           2.*YYK(6))
!        AYY(3,3)=C22*(2.*YYK(1)+2.*YYK(2)+6.*YYK(3)+2.*YYK(4)+2.*YYK(5)+
!     *           6.*YYK(6))
!        AYY(2,4)=-AYY(1,2)
!        AYY(3,4)=-AYY(1,3)
!        AYY(3,5)=-AYY(2,3)
!        DO 120 I=1,3
!        DO 120 J=I,3
!        AYY(I,J+3)=-AYY(I,J)
! 120    AYY(I+3,J+3)=AYY(I,J)
!        F1(1)=C12*(4.*YZK(1)+2.*YZK(2)+2.*YZK(3)+2.*YZK(4)+YZK(5)+
!     *        YZK(6))
!        F1(2)=C12*(2.*YZK(1)+4.*YZK(2)+2.*YZK(3)+YZK(4)+2.*YZK(5)+
!     *        YZK(6))
!        F1(3)=C12*(2.*YZK(1)+2.*YZK(2)+4.*YZK(3)+YZK(4)+YZK(5)+
!     *        2.*YZK(6))
!        F1(4)=C12*(2.*YZK(1)+YZK(2)+YZK(3)+4.*YZK(4)+2.*YZK(5)+
!     *        2.*YZK(6))
!        F1(5)=C12*(YZK(1)+2.*YZK(2)+YZK(3)+2.*YZK(4)+4.*YZK(5)+
!     *        2.*YZK(6))
!        F1(6)=C12*(YZK(1)+YZK(2)+2.*YZK(3)+2.*YZK(4)+2.*YZK(5)+
!     *        4.*YZK(6))
!        DO 130 I=1,3
!        DO 130 J=I,3
!        AYZ(I,J)=-CI(I)*F1(J)-CI(J)*F1(I)
! 130    AYZ(I+3,J+3)=CI(I)*F1(J+3)+CI(J)*F1(I+3)
!        DO 140 I=1,3
!        DO 140 J=1,3
! 140    AYZ(I,J+3)=CI(I)*F1(J)-CI(J)*F1(I+3)
!        AZZ1=C11*(3.*ZZK(1)+3.*ZZK(2)+3.*ZZK(3)+ZZK(4)+ZZK(5)+ZZK(6))
!        AZZ2=C11*(ZZK(1)+ZZK(2)+ZZK(3)+ZZK(4)+ZZK(5)+ZZK(6))
!        AZZ3=C11*(ZZK(1)+ZZK(2)+ZZK(3)+3.*ZZK(4)+3.*ZZK(5)+3.*ZZK(6))
!        DO 150 I=1,3
!        DO 150 J=I,3
!        AZZ(I,J)=CI(I)*CI(J)*AZZ1
! 150    AZZ(I+3,J+3)=CI(I)*CI(J)*AZZ3
!        DO 160 I=1,3
!        DO 160 J=1,3
! 160    AZZ(I,J+3)=CI(I)*CI(J)*AZZ2
!        DO 170 I=1,6
!        DO 170 J=I,6
! 170    AXX(I,J)=AXX(I,J)+AXY(I,J)+AXZ(I,J)+AYY(I,J)+AYZ(I,J)+AZZ(I,J)

C----   compute the gravity term Fij 
!        C13=W2/36.
!        C23=AREA/24.
!        FXZ1=C13*(2.*XZK(1)+2.*XZK(2)+2.*XZK(3)+XZK(4)+XZK(5)+XZK(6))
!        FXZ2=C13*(XZK(1)+XZK(2)+XZK(3)+2.*XZK(4)+2.*XZK(5)+2.*XZK(6))
!        DO 180 I=1,3
!        F1(I)=BI(I)*FXZ1
! 180    F1(I+3)=BI(I)*FXZ2
!        F2(1)=-C23*(2.*YZK(1)+YZK(2)+YZK(3)+2.*YZK(4)+YZK(5)+YZK(6))
!        F2(2)=-C23*(YZK(1)+2.*YZK(2)+YZK(3)+YZK(4)+2.*YZK(5)+YZK(6))
!        F2(3)=-C23*(YZK(1)+YZK(2)+2.*YZK(3)+YZK(4)+YZK(5)+2.*YZK(6))
!        F2(4)=-F2(1)
!        F2(5)=-F2(2)
!        F2(6)=-F2(3)
!        FZZ1=C13*(2.*ZZK(1)+2.*ZZK(2)+2.*ZZK(3)+ZZK(4)+ZZK(5)+ZZK(6))
!        FZZ2=C13*(ZZK(1)+ZZK(2)+ZZK(3)+2.*ZZK(4)+2.*ZZK(5)+2.*ZZK(6))
!        DO 190 I=1,3
!        F3(I)=CI(I)*FZZ1
! 190    F3(I+3)=CI(I)*FZZ2
!        DO 200 I=1,6
! 200    F1(I)=F1(I)+F2(I)+F3(I)

      ELSE


C--------------------    RECTANGULAR ELEMENT --------------------------
C        compute element matrices for rectangular element
C----------------------------------------------------------------------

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


       if(itschm.eq.2) then	! Newton-Raphson scheme is used.
C----------------------------------------------------------------------------
C                     Newton-Raphson Scheme
C     compute the derivative of aij wrt psi at each node of the element
C----------------------------------------------------------------------------

	  psi1111=9.*pg(1)-9.*pg(2)-3.*pg(3)+3.*pg(4)+3.*pg(5)
     *       -3.*pg(6)-pg(7)+pg(8) 
	  psi1112=24.*pg(1)-6.*pg(2)-2.*pg(3)+8.*pg(4)-6.*pg(5)
     *      -12.*pg(6)-4.*pg(7)-2.*pg(8) 
	  psi1113=24.*pg(1)-6.*pg(2)-12.*pg(3)-6.*pg(4)+8.*pg(5)
     *          -2.*pg(6)-4.*pg(7)-2.*pg(8) 
	  psi1122=9.*pg(1)+3.*pg(2)+1.*pg(3)+3.*pg(4)-9.*pg(5)
     *          -3.*pg(6)-pg(7)-3.*pg(8) 
	  psi1123=24.*pg(1)+8.*pg(2)-2.*pg(3)-6.*pg(4)-6.*pg(5)
     *          -2.*pg(6)-4.*pg(7)-12.*pg(8) 
	  psi1133=9.*pg(1)+3.*pg(2)-3.*pg(3)-9.*pg(4)+3.*pg(5)
     *          +pg(6)-pg(7)-3.*pg(8) 
        da(1,1)=c11*dk11(1)*psi1111+c12*dk12(1)*psi1112
     *         +c13*dk13(1)*psi1113+c22*dk22(1)*psi1122
     *         +c23*dk23(1)*psi1123+c33*dk33(1)*psi1133   

	  psi1211=psi1111
	  psi1212=12.*pg(1)+6.*pg(2)+2.*pg(3)+4.*pg(4)-3.*pg(5)
     *          -15.*pg(6)-5.*pg(7)-pg(8) 
	  psi1213=12.*pg(1)+6.*pg(2)-15.*pg(3)-3.*pg(4)+4.*pg(5)
     *          +2.*pg(6)-5.*pg(7)-pg(8) 
	  psi1222=3.*pg(1)+3.*pg(2)+pg(3)+pg(4)-3.*pg(5)
     *          -3.*pg(6)-pg(7)-pg(8) 
	  psi1223=8.*pg(1)+8.*pg(2)-2.*pg(3)-2.*pg(4)-2.*pg(5)
     *          -2.*pg(6)-4.*pg(7)-4.*pg(8) 
	  psi1233=3.*pg(1)+3.*pg(2)-3.*pg(3)-3.*pg(4)+pg(5)
     *          +pg(6)-pg(7)-pg(8) 
        da(1,2)=c11*dk11(2)*psi1211+c12*dk12(2)*psi1212
     *         +c13*dk13(2)*psi1213+c22*dk22(2)*psi1222
     *         +c23*dk23(2)*psi1223+c33*dk33(2)*psi1233   
 
	  psi1311= 3.*pg(1) -3.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1312= 4.*pg(1) +2.*pg(2) +2.*pg(3) +4.*pg(4) -1.*pg(5)
     *     	   -5.*pg(6) -5.*pg(7) -1.*pg(8) 
	  psi1313= 6.*pg(1) +3.*pg(2)-12.*pg(3) +3.*pg(4) +2.*pg(5)
     *    	   +1.*pg(6) -4.*pg(7) +1.*pg(8) 
     	  psi1322= 1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi1323= 4.*pg(1) +4.*pg(2) +2.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -5.*pg(7) -5.*pg(8) 
	  psi1333= 3.*pg(1) +3.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(1,3)=c11*dk11(3)*psi1311+c12*dk12(3)*psi1312
     *         +c13*dk13(3)*psi1313+c22*dk22(3)*psi1322
     *         +c23*dk23(3)*psi1323+c33*dk33(3)*psi1333   

	  psi1411= 3.*pg(1) -3.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1412= 8.*pg(1) -2.*pg(2) -2.*pg(3) +8.*pg(4) -2.*pg(5)
     *	  	   -4.*pg(6) -4.*pg(7) -2.*pg(8) 
	  psi1413=12.*pg(1) -3.*pg(2)-15.*pg(3) +6.*pg(4) +4.*pg(5)
     *	   -1.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi1422= 3.*pg(1) +1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi1423=12.*pg(1) +4.*pg(2) +2.*pg(3) +6.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) -5.*pg(7)-15.*pg(8) 
	  psi1433= 9.*pg(1) +3.*pg(2) -3.*pg(3) -9.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -3.*pg(8) 
        da(1,4)=c11*dk11(4)*psi1411+c12*dk12(4)*psi1412
     *         +c13*dk13(4)*psi1413+c22*dk22(4)*psi1422
     *         +c23*dk23(4)*psi1423+c33*dk33(4)*psi1433   
	  
	  psi1511= 3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1512=12.*pg(1) -3.*pg(2) -1.*pg(3) +4.*pg(4) +6.*pg(5)
     *	  -15.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi1513= 8.*pg(1) -2.*pg(2) -4.*pg(3) -2.*pg(4) +8.*pg(5)
     *	   -2.*pg(6) -4.*pg(7) -2.*pg(8) 
	  psi1522= 9.*pg(1) +3.*pg(2) +1.*pg(3) +3.*pg(4) -9.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi1523=12.*pg(1) +4.*pg(2) -1.*pg(3) -3.*pg(4) +6.*pg(5)
     *	   +2.*pg(6) -5.*pg(7)-15.*pg(8) 
	  psi1533= 3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -3.*pg(8) 
        da(1,5)=c11*dk11(5)*psi1511+c12*dk12(5)*psi1512
     *         +c13*dk13(5)*psi1513+c22*dk22(5)*psi1522
     *         +c23*dk23(5)*psi1523+c33*dk33(5)*psi1533   
	  
	  psi1611= 3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1612= 6.*pg(1) +3.*pg(2) +1.*pg(3) +2.*pg(4) +3.*pg(5)
     * 	  -12.*pg(6) -4.*pg(7) +1.*pg(8) 
	  psi1613= 4.*pg(1) +2.*pg(2) -5.*pg(3) -1.*pg(4) +4.*pg(5)
     *	   +2.*pg(6) -5.*pg(7) -1.*pg(8) 
	  psi1622= 3.*pg(1) +3.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi1623= 4.*pg(1) +4.*pg(2) -1.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +2.*pg(6) -5.*pg(7) -5.*pg(8) 
	  psi1633= 1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(1,6)=c11*dk11(6)*psi1611+c12*dk12(6)*psi1612
     *         +c13*dk13(6)*psi1613+c22*dk22(6)*psi1622
     *         +c23*dk23(6)*psi1623+c33*dk33(6)*psi1633   
	  
	  psi1711= 1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1712= 2.*pg(1) +1.*pg(2) +1.*pg(3) +2.*pg(4) +1.*pg(5)
     *	   -4.*pg(6) -4.*pg(7) +1.*pg(8) 
	  psi1713= 2.*pg(1) +1.*pg(2) -4.*pg(3) +1.*pg(4) +2.*pg(5)
     *	   +1.*pg(6) -4.*pg(7) +1.*pg(8) 
	  psi1722= 1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi1723= 2.*pg(1) +2.*pg(2) +1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -4.*pg(7) -4.*pg(8) 
	  psi1733= 1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(1,7)=c11*dk11(7)*psi1711+c12*dk12(7)*psi1712
     *         +c13*dk13(7)*psi1713+c22*dk22(7)*psi1722
     *         +c23*dk23(7)*psi1723+c33*dk33(7)*psi1733   

	  psi1811= 1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi1812= 4.*pg(1) -1.*pg(2) -1.*pg(3) +4.*pg(4) +2.*pg(5)
     *	   -5.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi1813= 4.*pg(1) -1.*pg(2) -5.*pg(3) +2.*pg(4) +4.*pg(5)
     *	   -1.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi1822= 3.*pg(1) +1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi1823= 6.*pg(1) +2.*pg(2) +1.*pg(3) +3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -4.*pg(7)-12.*pg(8) 
	  psi1833= 3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -3.*pg(8) 
        da(1,8)=c11*dk11(8)*psi1811+c12*dk12(8)*psi1812
     *         +c13*dk13(8)*psi1813+c22*dk22(8)*psi1822
     *         +c23*dk23(8)*psi1823+c33*dk33(8)*psi1833
        
	  psi2111=-9.*pg(1) +9.*pg(2) +3.*pg(3) -3.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2112=-6.*pg(1)-12.*pg(2) -4.*pg(3) -2.*pg(4)+15.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi2113=-6.*pg(1)-12.*pg(2) +3.*pg(3)+15.*pg(4) -2.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi2122= 3.*pg(1) +3.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi2123= 8.*pg(1) +8.*pg(2) -2.*pg(3) -2.*pg(4) -2.*pg(5)
     *	   -2.*pg(6) -4.*pg(7) -4.*pg(8) 
	  psi2133= 3.*pg(1) +3.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(2,1)=c11*dk11(1)*psi2111+c12*dk12(1)*psi2112
     *         +c13*dk13(1)*psi2113+c22*dk22(1)*psi2122
     *         +c23*dk23(1)*psi2123+c33*dk33(1)*psi2133

	  psi2211=-9.*pg(1) +9.*pg(2) +3.*pg(3) -3.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2212=+6.*pg(1)-24.*pg(2) -8.*pg(3) +2.*pg(4)+12.*pg(5)
     *	   +6.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi2213=+6.*pg(1)-24.*pg(2) +6.*pg(3)+12.*pg(4) +2.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi2222= 3.*pg(1) +9.*pg(2) +3.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -9.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi2223= 8.*pg(1)+24.*pg(2) -6.*pg(3) -2.*pg(4) -2.*pg(5)
     *	   -6.*pg(6)-12.*pg(7) -4.*pg(8) 
	  psi2233= 3.*pg(1) +9.*pg(2) -9.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(2,2)=c11*dk11(2)*psi2211+c12*dk12(2)*psi2212
     *         +c13*dk13(2)*psi2213+c22*dk22(2)*psi2222
     *         +c23*dk23(2)*psi2223+c33*dk33(2)*psi2233

	  psi2311=-3.*pg(1) +3.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2312=+2.*pg(1) -8.*pg(2) -8.*pg(3) +2.*pg(4) +4.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi2313=+3.*pg(1)-12.*pg(2) -6.*pg(3)+15.*pg(4) +1.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi2322= 1.*pg(1) +3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi2323= 4.*pg(1)+12.*pg(2) +6.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -3.*pg(6)-15.*pg(7) -5.*pg(8) 
	  psi2333= 3.*pg(1) +9.*pg(2) -9.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(2,3)=c11*dk11(3)*psi2311+c12*dk12(3)*psi2312
     *         +c13*dk13(3)*psi2313+c22*dk22(3)*psi2322
     *         +c23*dk23(3)*psi2323+c33*dk33(3)*psi2333

	  psi2411=-3.*pg(1) +3.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2412=-2.*pg(1) -4.*pg(2) -4.*pg(3) -2.*pg(4) +5.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi2413=-3.*pg(1) -6.*pg(2) -3.*pg(3)+12.*pg(4) -1.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi2422= 1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi2423= 4.*pg(1) +4.*pg(2) +2.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -5.*pg(7) -5.*pg(8) 
	  psi2433= 3.*pg(1) +3.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(2,4)=c11*dk11(4)*psi2411+c12*dk12(4)*psi2412
     *         +c13*dk13(4)*psi2413+c22*dk22(4)*psi2422
     *         +c23*dk23(4)*psi2423+c33*dk33(4)*psi2433

	  psi2511=-3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2512=-3.*pg(1) -6.*pg(2) -2.*pg(3) -1.*pg(4)+12.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi2513=-2.*pg(1) -4.*pg(2) +1.*pg(3) +5.*pg(4) -2.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi2522= 3.*pg(1) +3.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi2523= 4.*pg(1) +4.*pg(2) -1.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +2.*pg(6) +5.*pg(7) -5.*pg(8) 
	  psi2533= 1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(2,5)=c11*dk11(5)*psi2511+c12*dk12(5)*psi2512
     *         +c13*dk13(5)*psi2513+c22*dk22(5)*psi2522
     *         +c23*dk23(5)*psi2523+c33*dk33(5)*psi2533

	  psi2611=-3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2612=+3.*pg(1)-12.*pg(2) -4.*pg(3) +1.*pg(4)+15.*pg(5)
     *	   -6.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi2613=+2.*pg(1) -8.*pg(2) +2.*pg(3) +4.*pg(4) +2.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi2622= 3.*pg(1) +9.*pg(2) +3.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -9.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi2623= 4.*pg(1)+12.*pg(2) -3.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +6.*pg(6)+15.*pg(7) -5.*pg(8) 
	  psi2633= 1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(2,6)=c11*dk11(6)*psi2611+c12*dk12(6)*psi2612
     *         +c13*dk13(6)*psi2613+c22*dk22(6)*psi2622
     *         +c23*dk23(6)*psi2623+c33*dk33(6)*psi2633

	  psi2711=-1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2712=+1.*pg(1) -4.*pg(2) -4.*pg(3) +1.*pg(4) +5.*pg(5)
     *	   -2.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi2713=+1.*pg(1) -4.*pg(2) -2.*pg(3) +5.*pg(4) +1.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi2722= 1.*pg(1) +3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi2723= 2.*pg(1) +6.*pg(2) +3.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6)+12.*pg(7) -4.*pg(8) 
	  psi2733= 1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(2,7)=c11*dk11(7)*psi2711+c12*dk12(7)*psi2712
     *         +c13*dk13(7)*psi2713+c22*dk22(7)*psi2722
     *         +c23*dk23(7)*psi2723+c33*dk33(7)*psi2733

	  psi2811=-1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi2812=-1.*pg(1) -2.*pg(2) -2.*pg(3) -1.*pg(4) +4.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi2813=-1.*pg(1) -2.*pg(2) -1.*pg(3) +4.*pg(4) -1.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi2822= 1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi2823= 2.*pg(1) +2.*pg(2) +1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +4.*pg(7) -4.*pg(8) 
	  psi2833= 1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(2,8)=c11*dk11(8)*psi2811+c12*dk12(8)*psi2812
     *         +c13*dk13(8)*psi2813+c22*dk22(8)*psi2822
     *         +c23*dk23(8)*psi2823+c33*dk33(8)*psi2833

	  psi3111= -3.*pg(1) +3.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi3112= -2.*pg(1) -4.*pg(2) -4.*pg(3) -2.*pg(4) +5.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi3113=-12.*pg(1) +3.*pg(2) +6.*pg(3) +3.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi3122=  1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi3123= -2.*pg(1) -2.*pg(2) -4.*pg(3) -4.*pg(4) +5.*pg(5)
     *	   +5.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi3133= -3.*pg(1) -3.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(3,1)=c11*dk11(1)*psi3111+c12*dk12(1)*psi3112
     *         +c13*dk13(1)*psi3113+c22*dk22(1)*psi3122
     *         +c23*dk23(1)*psi3123+c33*dk33(1)*psi3133

	  psi3211= -3.*pg(1) +3.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi3212= +2.*pg(1) -8.*pg(2) -8.*pg(3) +2.*pg(4) +4.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi3213=-15.*pg(1) +6.*pg(2)+12.*pg(3) -3.*pg(4) -5.*pg(5)
     *	   +2.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi3222=  1.*pg(1) +3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi3223= -2.*pg(1) -6.*pg(2)-12.*pg(3) -4.*pg(4) +5.*pg(5)
     *	  +15.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi3233= -3.*pg(1) -9.*pg(2) +9.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(3,2)=c11*dk11(2)*psi3211+c12*dk12(2)*psi3212
     *         +c13*dk13(2)*psi3213+c22*dk22(2)*psi3222
     *         +c23*dk23(2)*psi3223+c33*dk33(2)*psi3233

	  psi3311= -3.*pg(1) +3.*pg(2) +9.*pg(3) -9.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi3312= +2.*pg(1) -8.*pg(2)-24.*pg(3) +6.*pg(4) +4.*pg(5)
     *	   +2.*pg(6) +6.*pg(7)+12.*pg(8) 
	  psi3313=-12.*pg(1) -6.*pg(2)+24.*pg(3) -6.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi3322=  1.*pg(1) +3.*pg(2) +9.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) -9.*pg(7) -3.*pg(8) 
	  psi3323= +2.*pg(1) -6.*pg(2)-24.*pg(3) -8.*pg(4) +4.*pg(5)
     *	  +12.*pg(6) +6.*pg(7) +2.*pg(8) 
	  psi3333= -3.*pg(1) -9.*pg(2) +9.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(3,3)=c11*dk11(3)*psi3311+c12*dk12(3)*psi3312
     *         +c13*dk13(3)*psi3313+c22*dk22(3)*psi3322
     *         +c23*dk23(3)*psi3323+c33*dk33(3)*psi3333

	  psi3411= -3.*pg(1) +3.*pg(2) +9.*pg(3) -9.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi3412= -2.*pg(1) -4.*pg(2)-12.*pg(3) -6.*pg(4) +5.*pg(5)
     *	   +1.*pg(6) +3.*pg(7)+15.*pg(8) 
	  psi3413=-15.*pg(1) -3.*pg(2)+12.*pg(3) +6.*pg(4) -5.*pg(5)
     *	   -1.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi3422=  1.*pg(1) +1.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -3.*pg(7) -3.*pg(8) 
	  psi3423= +2.*pg(1) +2.*pg(2) -8.*pg(3) -8.*pg(4) +4.*pg(5)
     *	   +4.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi3433= -3.*pg(1) -3.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(3,4)=c11*dk11(4)*psi3411+c12*dk12(4)*psi3412
     *         +c13*dk13(4)*psi3413+c22*dk22(4)*psi3422
     *         +c23*dk23(4)*psi3423+c33*dk33(4)*psi3433

	  psi3511= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi3512= -1.*pg(1) -2.*pg(2) -2.*pg(3) -1.*pg(4) +4.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi3513= -4.*pg(1) +1.*pg(2) +2.*pg(3) +1.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi3522=  1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi3523= -1.*pg(1) -1.*pg(2) -2.*pg(3) -2.*pg(4) +4.*pg(5)
     *	   +4.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi3533= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(3,5)=c11*dk11(5)*psi3511+c12*dk12(5)*psi3512
     *         +c13*dk13(5)*psi3513+c22*dk22(5)*psi3522
     *         +c23*dk23(5)*psi3523+c33*dk33(5)*psi3533

	  psi3611= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi3612= +1.*pg(1) -4.*pg(2) -4.*pg(3) +1.*pg(4) +5.*pg(5)
     *	   -2.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi3613= -5.*pg(1) +2.*pg(2) +4.*pg(3) -1.*pg(4) -5.*pg(5)
     *	   +2.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi3622=  1.*pg(1) +3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi3623= -1.*pg(1) -3.*pg(2) -6.*pg(3) -2.*pg(4) +4.*pg(5)
     *	  +12.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi3633= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(3,6)=c11*dk11(6)*psi3611+c12*dk12(6)*psi3612
     *         +c13*dk13(6)*psi3613+c22*dk22(6)*psi3622
     *         +c23*dk23(6)*psi3623+c33*dk33(6)*psi3633

	  psi3711= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi3712= +1.*pg(1) -4.*pg(2)-12.*pg(3) +3.*pg(4) +5.*pg(5)
     *	   -2.*pg(6) -6.*pg(7)+15.*pg(8) 
	  psi3713= -4.*pg(1) -2.*pg(2) +8.*pg(3) -2.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi3722=  1.*pg(1) +3.*pg(2) +9.*pg(3) +3.*pg(4) -1.*pg(5)
     *  	   -3.*pg(6) -9.*pg(7) -3.*pg(8) 
	  psi3723= +1.*pg(1) +3.*pg(2)-12.*pg(3) -4.*pg(4) +5.*pg(5)
     *	  +15.*pg(6) -6.*pg(7) -2.*pg(8) 
	  psi3733= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(3,7)=c11*dk11(7)*psi3711+c12*dk12(7)*psi3712
     *         +c13*dk13(7)*psi3713+c22*dk22(7)*psi3722
     *         +c23*dk23(7)*psi3723+c33*dk33(7)*psi3733

	  psi3811= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi3812= -1.*pg(1) -2.*pg(2) -6.*pg(3) -3.*pg(4) +4.*pg(5)
     *      -1.*pg(6) -3.*pg(7)+12.*pg(8) 
	  psi3813= -5.*pg(1) -1.*pg(2) +4.*pg(3) +2.*pg(4) -5.*pg(5)
     *	   -1.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi3822=  1.*pg(1) +1.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) -3.*pg(7) -3.*pg(8) 
	  psi3823= +1.*pg(1) +1.*pg(2) -4.*pg(3) -4.*pg(4) +5.*pg(5)
     *	   +5.*pg(6) -2.*pg(7) -2.*pg(8) 
	  psi3833= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(3,8)=c11*dk11(8)*psi3811+c12*dk12(8)*psi3812
     *         +c13*dk13(8)*psi3813+c22*dk22(8)*psi3822
     *         +c23*dk23(8)*psi3823+c33*dk33(8)*psi3833

	  psi4111= +3.*pg(1) -3.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi4112= +8.*pg(1) -2.*pg(2) -2.*pg(3) +8.*pg(4) -2.*pg(5)
     *    	   -4.*pg(6) -4.*pg(7) -2.*pg(8) 
	  psi4113= -6.*pg(1)+15.*pg(2) +3.*pg(3)-12.*pg(4) -2.*pg(5)
     *    	   +5.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi4122=  3.*pg(1) +1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi4123= -6.*pg(1) -2.*pg(2) -4.*pg(3)-12.*pg(4)+15.*pg(5)
     *    	   +5.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi4133= -9.*pg(1) -3.*pg(2) +3.*pg(3) +9.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(4,1)=c11*dk11(1)*psi4111+c12*dk12(1)*psi4112
     *         +c13*dk13(1)*psi4113+c22*dk22(1)*psi4122
     *         +c23*dk23(1)*psi4123+c33*dk33(1)*psi4133

	  psi4211= +3.*pg(1) -3.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi4212= +4.*pg(1) +2.*pg(2) +2.*pg(3) +4.*pg(4) -1.*pg(5)
     *    	   -5.*pg(6) -5.*pg(7) -1.*pg(8) 
	  psi4213= -3.*pg(1)+12.*pg(2) -3.*pg(3) -6.*pg(4) -1.*pg(5)
     *    	   +4.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi4222=  1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi4223= -2.*pg(1) -2.*pg(2) -4.*pg(3) -4.*pg(4) +5.*pg(5)
     *    	   +5.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi4233= -3.*pg(1) -3.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(4,2)=c11*dk11(2)*psi4211+c12*dk12(2)*psi4212
     *         +c13*dk13(2)*psi4213+c22*dk22(2)*psi4222
     *         +c23*dk23(2)*psi4223+c33*dk33(2)*psi4233

	  psi4311= +3.*pg(1) -3.*pg(2) -9.*pg(3) +9.*pg(4) +1.*pg(5)
     *     	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi4312= +4.*pg(1) +2.*pg(2) +6.*pg(3)+12.*pg(4) -1.*pg(5)
     *    	   -5.*pg(6)-15.*pg(7) -3.*pg(8) 
	  psi4313= +3.*pg(1)+15.*pg(2) -6.*pg(3)-12.*pg(4) +1.*pg(5)
     *    	   +5.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi4322=  1.*pg(1) +1.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) -3.*pg(8) 
	  psi4323= +2.*pg(1) +2.*pg(2) -8.*pg(3) -8.*pg(4) +4.*pg(5)
     *    	   +4.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi4333= -3.*pg(1) -3.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(4,3)=c11*dk11(3)*psi4311+c12*dk12(3)*psi4312
     *         +c13*dk13(3)*psi4313+c22*dk22(3)*psi4322
     *         +c23*dk23(3)*psi4323+c33*dk33(3)*psi4333

	  psi4411= +3.*pg(1) -3.*pg(2) -9.*pg(3) +9.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi4412= +8.*pg(1) -2.*pg(2) -6.*pg(3)+24.*pg(4) -2.*pg(5)
     *    	   -4.*pg(6)-12.*pg(7) -6.*pg(8) 
	  psi4413= +6.*pg(1)+12.*pg(2) +6.*pg(3)-24.*pg(4) +2.*pg(5)
     *    	   +4.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi4422= +3.*pg(1) +1.*pg(2) +3.*pg(3) +9.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) -9.*pg(8) 
	  psi4423= +6.*pg(1) +2.*pg(2) -8.*pg(3)-24.*pg(4)+12.*pg(5)
     *    	   +4.*pg(6) +2.*pg(7) +6.*pg(8) 
	  psi4433= -9.*pg(1) -3.*pg(2) +3.*pg(3) +9.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(4,4)=c11*dk11(4)*psi4411+c12*dk12(4)*psi4412
     *         +c13*dk13(4)*psi4413+c22*dk22(4)*psi4422
     *         +c23*dk23(4)*psi4423+c33*dk33(4)*psi4433

	  psi4511=  1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi4512= +4.*pg(1) -1.*pg(2) -1.*pg(3) +4.*pg(4) +2.*pg(5)
     *    	   -5.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi4513= -2.*pg(1) +5.*pg(2) +1.*pg(3) -4.*pg(4) -2.*pg(5)
     *    	   +5.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi4522=  3.*pg(1) +1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi4523= -3.*pg(1) -1.*pg(2) -2.*pg(3) -6.*pg(4)+12.*pg(5)
     *    	   +4.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi4533= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(4,5)=c11*dk11(5)*psi4511+c12*dk12(5)*psi4512
     *         +c13*dk13(5)*psi4513+c22*dk22(5)*psi4522
     *         +c23*dk23(5)*psi4523+c33*dk33(5)*psi4533

	  psi4611= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
   	  psi4612= +2.*pg(1) +1.*pg(2) +1.*pg(3) +2.*pg(4) +1.*pg(5)
     *    	   -4.*pg(6) -4.*pg(7) +1.*pg(8) 
	  psi4613= -1.*pg(1) +4.*pg(2) -1.*pg(3) -2.*pg(4) -1.*pg(5)
     *    	   +4.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi4622=  1.*pg(1) +1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi4623= -1.*pg(1) -1.*pg(2) -2.*pg(3) -2.*pg(4) +4.*pg(5)
     *    	   +4.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi4633= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(4,6)=c11*dk11(6)*psi4611+c12*dk12(6)*psi4612
     *         +c13*dk13(6)*psi4613+c22*dk22(6)*psi4622
     *         +c23*dk23(6)*psi4623+c33*dk33(6)*psi4633

	  psi4711= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi4712= +2.*pg(1) +1.*pg(2) +3.*pg(3) +6.*pg(4) +1.*pg(5)
     *    	   -4.*pg(6)-12.*pg(7) +3.*pg(8) 
	  psi4713= +1.*pg(1) +5.*pg(2) -2.*pg(3) -4.*pg(4) +1.*pg(5)
     *    	   +5.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi4722= +1.*pg(1) +1.*pg(2) +3.*pg(3) +3.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) -3.*pg(8) 
	  psi4723= +1.*pg(1) +1.*pg(2) -4.*pg(3) -4.*pg(4) +5.*pg(5)
     *    	   +5.*pg(6) -2.*pg(7) -2.*pg(8) 
	  psi4733= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(4,7)=c11*dk11(7)*psi4711+c12*dk12(7)*psi4712
     *         +c13*dk13(7)*psi4713+c22*dk22(7)*psi4722
     *         +c23*dk23(7)*psi4723+c33*dk33(7)*psi4733

	  psi4811= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi4812= +4.*pg(1) -1.*pg(2) -3.*pg(3)+12.*pg(4) +2.*pg(5)
     *    	   -5.*pg(6)+15.*pg(7) +6.*pg(8) 
	  psi4813= +2.*pg(1) +4.*pg(2) +2.*pg(3) -8.*pg(4) +2.*pg(5)
     *    	   +4.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi4822= +3.*pg(1) +1.*pg(2) +3.*pg(3) +9.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) -3.*pg(7) -9.*pg(8) 
	  psi4823= +3.*pg(1) +1.*pg(2) -4.*pg(3)-12.*pg(4)+15.*pg(5)
     *    	   +5.*pg(6) -2.*pg(7) -6.*pg(8) 
	  psi4833= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *    	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(4,8)=c11*dk11(8)*psi4811+c12*dk12(8)*psi4812
     *         +c13*dk13(8)*psi4813+c22*dk22(8)*psi4822
     *         +c23*dk23(8)*psi4823+c33*dk33(8)*psi4833

	  psi5111= +3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi5112= -6.*pg(1)+15.*pg(2) +5.*pg(3) -2.*pg(4)-12.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi5113= +8.*pg(1) -2.*pg(2) -4.*pg(3) -2.*pg(4) +8.*pg(5)
     *	   -2.*pg(6) -4.*pg(7) -2.*pg(8) 
	  psi5122= -9.*pg(1) -3.*pg(2) -1.*pg(3) -3.*pg(4) +9.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi5123= -6.*pg(1) -2.*pg(2) +5.*pg(3)+15.*pg(4)-12.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi5133= +3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -3.*pg(8) 
        da(5,1)=c11*dk11(1)*psi5111+c12*dk12(1)*psi5112
     *         +c13*dk13(1)*psi5113+c22*dk22(1)*psi5122
     *         +c23*dk23(1)*psi5123+c33*dk33(1)*psi5133

	  psi5211= +3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi5212= -3.*pg(1)+12.*pg(2) +4.*pg(3) -1.*pg(4) -6.*pg(5)
     *	   -3.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi5213= +4.*pg(1) +2.*pg(2) -5.*pg(3) -1.*pg(4) +4.*pg(5)
     *	   +2.*pg(6) -5.*pg(7) -1.*pg(8) 
	  psi5222= -3.*pg(1) -3.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi5223= -2.*pg(1) -2.*pg(2) +5.*pg(3) +5.*pg(4) -4.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi5233= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(5,2)=c11*dk11(2)*psi5211+c12*dk12(2)*psi5212
     *         +c13*dk13(2)*psi5213+c22*dk22(2)*psi5222
     *         +c23*dk23(2)*psi5223+c33*dk33(2)*psi5233

	  psi5311= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi5312= -1.*pg(1) +4.*pg(2) +4.*pg(3) -1.*pg(4) -2.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi5313= +2.*pg(1) +1.*pg(2) -4.*pg(3) +1.*pg(4) +2.*pg(5)
     *	   +1.*pg(6) -4.*pg(7) +1.*pg(8) 
	  psi5322= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi5323= -1.*pg(1) -1.*pg(2) +4.*pg(3) +4.*pg(4) -2.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi5333= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(5,3)=c11*dk11(3)*psi5311+c12*dk12(3)*psi5312
     *         +c13*dk13(3)*psi5313+c22*dk22(3)*psi5322
     *         +c23*dk23(3)*psi5323+c33*dk33(3)*psi5333

	  psi5411= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi5412= -2.*pg(1) +5.*pg(2) +5.*pg(3) -2.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi5413= +4.*pg(1) -1.*pg(2) -5.*pg(3) +2.*pg(4) +4.*pg(5)
     *	   -1.*pg(6) -5.*pg(7) +2.*pg(8) 
	  psi5422= -3.*pg(1) -1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi5423= -3.*pg(1) -1.*pg(2) +4.*pg(3)+12.*pg(4) -6.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) -3.*pg(8) 
	  psi5433= +3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -3.*pg(8) 
        da(5,4)=c11*dk11(4)*psi5411+c12*dk12(4)*psi5412
     *         +c13*dk13(4)*psi5413+c22*dk22(4)*psi5422
     *         +c23*dk23(4)*psi5423+c33*dk33(4)*psi5433

	  psi5511= +3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +9.*pg(5)
     *	   -9.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi5512= +6.*pg(1)+12.*pg(2) +4.*pg(3) +2.*pg(4)-24.*pg(5)
     *	   +6.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi5513= +8.*pg(1) -2.*pg(2) -4.*pg(3) -2.*pg(4)+24.*pg(5)
     *	   -6.*pg(6)-12.*pg(7) -6.*pg(8) 
	  psi5522= -9.*pg(1) -3.*pg(2) -1.*pg(3) -3.*pg(4) +9.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi5523= +6.*pg(1) +2.*pg(2) +4.*pg(3)+12.*pg(4)-24.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +6.*pg(8) 
	  psi5533= +3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +9.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -9.*pg(8) 
        da(5,5)=c11*dk11(5)*psi5511+c12*dk12(5)*psi5512
     *         +c13*dk13(5)*psi5513+c22*dk22(5)*psi5522
     *         +c23*dk23(5)*psi5523+c33*dk33(5)*psi5533

	  psi5611= +3.*pg(1) -3.*pg(2) -1.*pg(3) +1.*pg(4) +9.*pg(5)
     *	   -9.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi5612= +3.*pg(1)+15.*pg(2) +5.*pg(3) +1.*pg(4)-12.*pg(5)
     *	   -6.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi5613= +4.*pg(1) +2.*pg(2) -5.*pg(3) -1.*pg(4)+12.*pg(5)
     *	   +6.*pg(6)-15.*pg(7) -3.*pg(8) 
	  psi5622= -3.*pg(1) -3.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5) 
     *	  +3.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi5623= +2.*pg(1) +2.*pg(2) +4.*pg(3) +4.*pg(4) -8.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi5633= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -3.*pg(8) 
        da(5,6)=c11*dk11(6)*psi5611+c12*dk12(6)*psi5612
     *         +c13*dk13(6)*psi5613+c22*dk22(6)*psi5622
     *         +c23*dk23(6)*psi5623+c33*dk33(6)*psi5633

	  psi5711= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi5712= +1.*pg(1) +5.*pg(2) +5.*pg(3) +1.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi5713= +2.*pg(1) +1.*pg(2) -4.*pg(3) +1.*pg(4) +6.*pg(5)
     *	   +3.*pg(6)-12.*pg(7) +3.*pg(8) 
	  psi5722= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi5723= +1.*pg(1) +1.*pg(2) +5.*pg(3) +5.*pg(4) -4.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) -2.*pg(8) 
	  psi5733= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -3.*pg(8) 
        da(5,7)=c11*dk11(7)*psi5711+c12*dk12(7)*psi5712
     *         +c13*dk13(7)*psi5713+c22*dk22(7)*psi5722
     *         +c23*dk23(7)*psi5723+c33*dk33(7)*psi5733

	  psi5811= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi5812= +2.*pg(1) +4.*pg(2) +4.*pg(3) +2.*pg(4) -8.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi5813= +4.*pg(1) -1.*pg(2) -5.*pg(3) +2.*pg(4)+12.*pg(5)
     *	   -3.*pg(6)-15.*pg(7) +6.*pg(8) 
	  psi5822= -3.*pg(1) -1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi5823= +3.*pg(1) +1.*pg(2) +5.*pg(3)+15.*pg(4)-12.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) -6.*pg(8) 
	  psi5833= +3.*pg(1) +1.*pg(2) -1.*pg(3) -3.*pg(4) +9.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -9.*pg(8) 
        da(5,8)=c11*dk11(8)*psi5811+c12*dk12(8)*psi5812
     *         +c13*dk13(8)*psi5813+c22*dk22(8)*psi5822
     *         +c23*dk23(8)*psi5823+c33*dk33(8)*psi5833
	 
	  psi6111= -3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi6112=-12.*pg(1) +3.*pg(2) +1.*pg(3) -4.*pg(4) +3.*pg(5)
     *	   +6.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi6113= -2.*pg(1) -4.*pg(2) +1.*pg(3) +5.*pg(4) -2.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +5.*pg(8) 
	  psi6122= -3.*pg(1) -3.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi6123= -2.*pg(1) -2.*pg(2) +5.*pg(3) +5.*pg(4) -4.*pg(5)
     *	   -4.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi6133= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(6,1)=c11*dk11(1)*psi6111+c12*dk12(1)*psi6112
     *         +c13*dk13(1)*psi6113+c22*dk22(1)*psi6122
     *         +c23*dk23(1)*psi6123+c33*dk33(1)*psi6133

	  psi6211= -3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi6212=-15.*pg(1) +6.*pg(2) +2.*pg(3) -5.*pg(4) -3.*pg(5)
     *	  +12.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi6213= +2.*pg(1) -8.*pg(2) +2.*pg(3) +4.*pg(4) +2.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +4.*pg(8) 
	  psi6222= -3.*pg(1) -9.*pg(2) -3.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +9.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi6223= -2.*pg(1) -6.*pg(2)+15.*pg(3) +5.*pg(4) -4.*pg(5)
     *	  -12.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi6233= +1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(6,2)=c11*dk11(2)*psi6211+c12*dk12(2)*psi6212
     *         +c13*dk13(2)*psi6213+c22*dk22(2)*psi6222
     *         +c23*dk23(2)*psi6223+c33*dk33(2)*psi6233

	  psi6311= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi6312= -5.*pg(1) +2.*pg(2) +2.*pg(3) -5.*pg(4) -1.*pg(5)
     *	   +4.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi6313= +1.*pg(1) -4.*pg(2) -2.*pg(3) +5.*pg(4) +1.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) +5.*pg(8) 
	  psi6322= -1.*pg(1) -3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi6323= -1.*pg(1) -3.*pg(2)+12.*pg(3) +4.*pg(4) -2.*pg(5)
     *	   -6.*pg(6) -3.*pg(7) -1.*pg(8) 
	  psi6333= +1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -1.*pg(8) 
        da(6,3)=c11*dk11(3)*psi6311+c12*dk12(3)*psi6312
     *         +c13*dk13(3)*psi6313+c22*dk22(3)*psi6322
     *         +c23*dk23(3)*psi6323+c33*dk33(3)*psi6333

	  psi6411= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi6412= -4.*pg(1) +1.*pg(2) +1.*pg(3) -4.*pg(4) +1.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi6413= -1.*pg(1) -2.*pg(2) -1.*pg(3) +4.*pg(4) -1.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) +4.*pg(8) 
	  psi6422= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     * 	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi6423= -1.*pg(1) -1.*pg(2) +4.*pg(3) +4.*pg(4) -2.*pg(5)
     *	   -2.*pg(6) -1.*pg(7) -1.*pg(8) 
	  psi6433= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) -1.*pg(7) -1.*pg(8) 
        da(6,4)=c11*dk11(4)*psi6411+c12*dk12(4)*psi6412
     *         +c13*dk13(4)*psi6413+c22*dk22(4)*psi6422
     *         +c23*dk23(4)*psi6423+c33*dk33(4)*psi6433

	  psi6511= -3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -9.*pg(5)
     *	   +9.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi6512=-15.*pg(1) -3.*pg(2) -1.*pg(3) -5.*pg(4) +6.*pg(5)
     *	  +12.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi6513= -2.*pg(1) -4.*pg(2) +1.*pg(3) +5.*pg(4) -6.*pg(5)
     *	  -12.*pg(6) +3.*pg(7)+15.*pg(8) 
	  psi6522= -3.*pg(1) -3.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi6523= +2.*pg(1) +2.*pg(2) +4.*pg(3) +4.*pg(4) -8.*pg(5)
     *	   -8.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi6533= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -3.*pg(8) 
        da(6,5)=c11*dk11(5)*psi6511+c12*dk12(5)*psi6512
     *         +c13*dk13(5)*psi6513+c22*dk22(5)*psi6522
     *         +c23*dk23(5)*psi6523+c33*dk33(5)*psi6533

	  psi6611= -3.*pg(1) +3.*pg(2) +1.*pg(3) -1.*pg(4) -9.*pg(5)
     *	   +9.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi6612=-12.*pg(1) -6.*pg(2) -2.*pg(3) -4.*pg(4) -6.*pg(5)
     *	  +24.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi6613= +2.*pg(1) -8.*pg(2) +2.*pg(3) +4.*pg(4) +6.*pg(5)
     *	  -24.*pg(6) +6.*pg(7)+12.*pg(8) 
	  psi6622= -3.*pg(1) -9.*pg(2) -3.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +9.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi6623= +2.*pg(1) +6.*pg(2)+12.*pg(3) +4.*pg(4) -8.*pg(5)
     *	  -24.*pg(6) +6.*pg(7) +2.*pg(8) 
	  psi6633= +1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +9.*pg(6) -9.*pg(7) -3.*pg(8) 
        da(6,6)=c11*dk11(6)*psi6611+c12*dk12(6)*psi6612
     *         +c13*dk13(6)*psi6613+c22*dk22(6)*psi6622
     *         +c23*dk23(6)*psi6623+c33*dk33(6)*psi6633

	  psi6711= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi6712= -4.*pg(1) -2.*pg(2) -2.*pg(3) -4.*pg(4) -2.*pg(5)
     *	   +8.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi6713= +1.*pg(1) -4.*pg(2) -2.*pg(3) +5.*pg(4) +3.*pg(5)
     *	  -12.*pg(6) -6.*pg(7)+15.*pg(8) 
	  psi6722= -1.*pg(1) -3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi6723= +1.*pg(1) +3.*pg(2)+15.*pg(3) +5.*pg(4) -4.*pg(5)
     *	  -12.*pg(6) -6.*pg(7) -2.*pg(8) 
	  psi6733= +1.*pg(1) +3.*pg(2) -3.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +9.*pg(6) -9.*pg(7) -3.*pg(8) 
        da(6,7)=c11*dk11(7)*psi6711+c12*dk12(7)*psi6712
     *         +c13*dk13(7)*psi6713+c22*dk22(7)*psi6722
     *         +c23*dk23(7)*psi6723+c33*dk33(7)*psi6733

	  psi6811= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi6812= -5.*pg(1) -1.*pg(2) -1.*pg(3) -5.*pg(4) +2.*pg(5)
     *	   +4.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi6813= -1.*pg(1) -2.*pg(2) -1.*pg(3) +4.*pg(4) -3.*pg(5)
     *	   -6.*pg(6) -3.*pg(7)+12.*pg(8) 
	  psi6822= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi6823= +1.*pg(1) +1.*pg(2) +5.*pg(3) +5.*pg(4) -4.*pg(5)
     *	   -4.*pg(6) -2.*pg(7) -2.*pg(8) 
	  psi6833= +1.*pg(1) +1.*pg(2) -1.*pg(3) -1.*pg(4) +3.*pg(5)
     *	   +3.*pg(6) -3.*pg(7) -3.*pg(8) 
        da(6,8)=c11*dk11(8)*psi6811+c12*dk12(8)*psi6812
     *         +c13*dk13(8)*psi6813+c22*dk22(8)*psi6822
     *         +c23*dk23(8)*psi6823+c33*dk33(8)*psi6833

		  psi7111= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi7112= -4.*pg(1) +1.*pg(2) +1.*pg(3) -4.*pg(4) +1.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi7113= -4.*pg(1) +1.*pg(2) +2.*pg(3) +1.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +1.*pg(8) 
	  psi7122= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi7123= -4.*pg(1) -4.*pg(2) +1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi7133= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(7,1)=c11*dk11(1)*psi7111+c12*dk12(1)*psi7112
     *         +c13*dk13(1)*psi7113+c22*dk22(1)*psi7122
     *         +c23*dk23(1)*psi7123+c33*dk33(1)*psi7133

	  psi7211= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -1.*pg(8) 
	  psi7212= -5.*pg(1) +2.*pg(2) +2.*pg(3) -5.*pg(4) -1.*pg(5)
     *	   +4.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi7213= -5.*pg(1) +2.*pg(2) +4.*pg(3) -1.*pg(4) -5.*pg(5)
     *	   +2.*pg(6) +4.*pg(7) -1.*pg(8) 
	  psi7222= -1.*pg(1) -3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi7223= -4.*pg(1)-12.*pg(2) +3.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +6.*pg(7) +2.*pg(8) 
	  psi7233= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(7,2)=c11*dk11(2)*psi7211+c12*dk12(2)*psi7212
     *         +c13*dk13(2)*psi7213+c22*dk22(2)*psi7222
     *         +c23*dk23(2)*psi7223+c33*dk33(2)*psi7233

	  psi7311= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi7312= -5.*pg(1) +2.*pg(2) +6.*pg(3)-15.*pg(4) -1.*pg(5)
     *	   +4.*pg(6)+12.*pg(7) -3.*pg(8) 
	  psi7313= -4.*pg(1) -2.*pg(2) +8.*pg(3) -2.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi7322= -1.*pg(1) -3.*pg(2) -9.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +9.*pg(7) +3.*pg(8) 
	  psi7323= -5.*pg(1)-15.*pg(2) +6.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -3.*pg(6)+12.*pg(7) +4.*pg(8) 
	  psi7333= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +1.*pg(8) 
        da(7,3)=c11*dk11(3)*psi7311+c12*dk12(3)*psi7312
     *         +c13*dk13(3)*psi7313+c22*dk22(3)*psi7322
     *         +c23*dk23(3)*psi7323+c33*dk33(3)*psi7333

	  psi7411= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi7412= -4.*pg(1) +1.*pg(2) +3.*pg(3)-12.*pg(4) +1.*pg(5)
     *	   +2.*pg(6) +6.*pg(7) +3.*pg(8) 
	  psi7413= -5.*pg(1) -1.*pg(2) +4.*pg(3) +2.*pg(4) -5.*pg(5)
     *	   -1.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi7422= -1.*pg(1) -1.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +3.*pg(8) 
	  psi7423= -5.*pg(1) -5.*pg(2) +2.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +4.*pg(7) +4.*pg(8) 
	  psi7433= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(7,4)=c11*dk11(4)*psi7411+c12*dk12(4)*psi7412
     *         +c13*dk13(4)*psi7413+c22*dk22(4)*psi7422
     *         +c23*dk23(4)*psi7423+c33*dk33(4)*psi7433

	  psi7511= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi7512= -5.*pg(1) -1.*pg(2) -1.*pg(3) -5.*pg(4) +2.*pg(5)
     *	   +4.*pg(6) +4.*pg(7) +2.*pg(8) 
	  psi7513= -4.*pg(1) +1.*pg(2) +2.*pg(3) +1.*pg(4)-12.*pg(5)
     *	   +3.*pg(6) +6.*pg(7) +3.*pg(8) 
	  psi7522= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi7523= -5.*pg(1) +5.*pg(2) -1.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +2.*pg(6) +4.*pg(7) +4.*pg(8) 
	  psi7533= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +3.*pg(8) 
        da(7,5)=c11*dk11(5)*psi7511+c12*dk12(5)*psi7512
     *         +c13*dk13(5)*psi7513+c22*dk22(5)*psi7522
     *         +c23*dk23(5)*psi7523+c33*dk33(5)*psi7533

	  psi7611= -1.*pg(1) +1.*pg(2) +1.*pg(3) -1.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) -3.*pg(8) 
	  psi7612= -4.*pg(1) -2.*pg(2) -2.*pg(3) -4.*pg(4) -2.*pg(5)
     *	   +8.*pg(6) +8.*pg(7) -2.*pg(8) 
	  psi7613= -5.*pg(1) +2.*pg(2) +4.*pg(3) -1.*pg(4)-15.*pg(5)
     *	   +6.*pg(6)+12.*pg(7) -3.*pg(8) 
	  psi7622= -1.*pg(1) -3.*pg(2) -3.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +3.*pg(7) +1.*pg(8) 
	  psi7623= -5.*pg(1)+15.*pg(2) -3.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +6.*pg(6)+12.*pg(7) +4.*pg(8) 
	  psi7633= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -9.*pg(6) +9.*pg(7) +3.*pg(8) 
        da(7,6)=c11*dk11(6)*psi7611+c12*dk12(6)*psi7612
     *         +c13*dk13(6)*psi7613+c22*dk22(6)*psi7622
     *         +c23*dk23(6)*psi7623+c33*dk33(6)*psi7633

	  psi7711= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +9.*pg(7) -9.*pg(8) 
	  psi7712= -4.*pg(1) -2.*pg(2) -6.*pg(3)-12.*pg(4) -2.*pg(5)
     *	   +8.*pg(6)+24.*pg(7) -6.*pg(8) 
	  psi7713= -4.*pg(1) -2.*pg(2) +8.*pg(3) -2.*pg(4)-12.*pg(5)
     *	   -6.*pg(6)+24.*pg(7) -6.*pg(8) 
	  psi7722= -1.*pg(1) -3.*pg(2) -9.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +3.*pg(6) +9.*pg(7) +3.*pg(8) 
	  psi7723= -4.*pg(1)+12.*pg(2) -6.*pg(3) -2.*pg(4) -2.*pg(5)
     *	   -6.*pg(6)+24.*pg(7) +8.*pg(8) 
	  psi7733= -1.*pg(1) -3.*pg(2) +3.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -9.*pg(6) +9.*pg(7) +3.*pg(8) 
        da(7,7)=c11*dk11(7)*psi7711+c12*dk12(7)*psi7712
     *         +c13*dk13(7)*psi7713+c22*dk22(7)*psi7722
     *         +c23*dk23(7)*psi7723+c33*dk33(7)*psi7733

	  psi7811= -1.*pg(1) +1.*pg(2) +3.*pg(3) -3.*pg(4) -3.*pg(5)
     *	   +3.*pg(6) +9.*pg(7) -9.*pg(8) 
	  psi7812= -5.*pg(1) -1.*pg(2) -3.*pg(3)-15.*pg(4) +2.*pg(5)
     *	   +4.*pg(6)+12.*pg(7) +6.*pg(8) 
	  psi7813= -5.*pg(1) -1.*pg(2) +4.*pg(3) +2.*pg(4)-15.*pg(5)
     *	   -3.*pg(6)+12.*pg(7) +6.*pg(8) 
	  psi7822= -1.*pg(1) -1.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +3.*pg(8) 
	  psi7823= -4.*pg(1) +4.*pg(2) -2.*pg(3) -2.*pg(4) -2.*pg(5)
     *	   -2.*pg(6) +8.*pg(7) +8.*pg(8) 
	  psi7833= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +3.*pg(8) 
        da(7,8)=c11*dk11(8)*psi7811+c12*dk12(8)*psi7812
     *         +c13*dk13(8)*psi7813+c22*dk22(8)*psi7822
     *         +c23*dk23(8)*psi7823+c33*dk33(8)*psi7833

	  psi8111= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi8112= -2.*pg(1) +5.*pg(2) +5.*pg(3) -2.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi8113= -2.*pg(1) +5.*pg(2) +1.*pg(3) -4.*pg(4) -2.*pg(5)
     *	   +5.*pg(6) +1.*pg(7) -4.*pg(8) 
	  psi8122= -3.*pg(1) -1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     * 	   +1.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi8123=-12.*pg(1) -4.*pg(2) +1.*pg(3) +3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +6.*pg(8) 
	  psi8133= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(8,1)=c11*dk11(1)*psi8111+c12*dk12(1)*psi8112
     *         +c13*dk13(1)*psi8113+c22*dk22(1)*psi8122
     *         +c23*dk23(1)*psi8123+c33*dk33(1)*psi8133

	  psi8211= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) +1.*pg(8) 
	  psi8212= -1.*pg(1) +4.*pg(2) +4.*pg(3) -1.*pg(4) -2.*pg(5)
     *	   -1.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi8213= -1.*pg(1) +4.*pg(2) -1.*pg(3) -2.*pg(4) -1.*pg(5)
     *	   +4.*pg(6) -1.*pg(7) -2.*pg(8) 
	  psi8222= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi8223= -4.*pg(1) -4.*pg(2) +1.*pg(3) +1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +2.*pg(7) +2.*pg(8) 
	  psi8233= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(8,2)=c11*dk11(2)*psi8211+c12*dk12(2)*psi8212
     *         +c13*dk13(2)*psi8213+c22*dk22(2)*psi8222
     *         +c23*dk23(2)*psi8223+c33*dk33(2)*psi8233

	  psi8311= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi8312= -1.*pg(1) +4.*pg(2)+12.*pg(3) -3.*pg(4) -2.*pg(5)
     *	   -1.*pg(6) -3.*pg(7) -6.*pg(8) 
	  psi8313= +1.*pg(1) +5.*pg(2) -2.*pg(3) -4.*pg(4) +1.*pg(5)
     *	   +5.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi8322= -1.*pg(1) -1.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +3.*pg(8) 
	  psi8323= -5.*pg(1) -5.*pg(2) +2.*pg(3) +2.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +4.*pg(7) +4.*pg(8) 
	  psi8333= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -1.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +1.*pg(8) 
        da(8,3)=c11*dk11(3)*psi8311+c12*dk12(3)*psi8312
     *         +c13*dk13(3)*psi8313+c22*dk22(3)*psi8322
     *         +c23*dk23(3)*psi8323+c33*dk33(3)*psi8333

	  psi8411= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +1.*pg(5)
     *	   -1.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi8412= -2.*pg(1) +5.*pg(2)+15.*pg(3) -6.*pg(4) -4.*pg(5)
     *	   +1.*pg(6) +3.*pg(7)-12.*pg(8) 
	  psi8413= +2.*pg(1) +4.*pg(2) +2.*pg(3) -8.*pg(4) +2.*pg(5)
     *	   +4.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi8422= -3.*pg(1) -1.*pg(2) -3.*pg(3) -9.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +9.*pg(8) 
	  psi8423=-15.*pg(1) -5.*pg(2) +2.*pg(3) +6.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) +4.*pg(7)+12.*pg(8) 
	  psi8433= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -3.*pg(5)
     *	   -1.*pg(6) +1.*pg(7) +3.*pg(8) 
        da(8,4)=c11*dk11(4)*psi8411+c12*dk12(4)*psi8412
     *         +c13*dk13(4)*psi8413+c22*dk22(4)*psi8422
     *         +c23*dk23(4)*psi8423+c33*dk33(4)*psi8433

	  psi8511= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     * 	   -3.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi8512= +2.*pg(1) +4.*pg(2) +4.*pg(3) +2.*pg(4) -8.*pg(5)
     *	   +2.*pg(6) +2.*pg(7) -8.*pg(8) 
	  psi8513= -2.*pg(1) +5.*pg(2) +1.*pg(3) -4.*pg(4) -6.*pg(5)
     *	  +15.*pg(6) +3.*pg(7)-12.*pg(8) 
	  psi8522= -3.*pg(1) -1.*pg(2) -1.*pg(3) -3.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +3.*pg(8) 
	  psi8523=-15.*pg(1) -5.*pg(2) -1.*pg(3) -3.*pg(4) +6.*pg(5)
     *	   +2.*pg(6) +4.*pg(7)+12.*pg(8) 
	  psi8533= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -9.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +9.*pg(8) 
        da(8,5)=c11*dk11(5)*psi8511+c12*dk12(5)*psi8512
     *         +c13*dk13(5)*psi8513+c22*dk22(5)*psi8522
     *         +c23*dk23(5)*psi8523+c33*dk33(5)*psi8533

	  psi8611= +1.*pg(1) -1.*pg(2) -1.*pg(3) +1.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -3.*pg(7) +3.*pg(8) 
	  psi8612= +1.*pg(1) +5.*pg(2) +5.*pg(3) +1.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) -2.*pg(7) -4.*pg(8) 
	  psi8613= -1.*pg(1) +4.*pg(2) -1.*pg(3) -2.*pg(4) -3.*pg(5)
     *	  +12.*pg(6) -3.*pg(7) -6.*pg(8) 
	  psi8622= -1.*pg(1) -1.*pg(2) -1.*pg(3) -1.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +1.*pg(7) +1.*pg(8) 
	  psi8623= -5.*pg(1) -5.*pg(2) -1.*pg(3) -1.*pg(4) +2.*pg(5)
     *	   +2.*pg(6) +4.*pg(7) +4.*pg(8) 
	  psi8633= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     * 	   -3.*pg(6) +3.*pg(7) +3.*pg(8) 
        da(8,6)=c11*dk11(6)*psi8611+c12*dk12(6)*psi8612
     *         +c13*dk13(6)*psi8613+c22*dk22(6)*psi8622
     *         +c23*dk23(6)*psi8623+c33*dk33(6)*psi8633

	  psi8711= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -9.*pg(7) +9.*pg(8) 
	  psi8712= +1.*pg(1) +5.*pg(2)+15.*pg(3) +3.*pg(4) -4.*pg(5)
     *	   -2.*pg(6) -6.*pg(7)-12.*pg(8) 
	  psi8713= +1.*pg(1) +5.*pg(2) -2.*pg(3) -4.*pg(4) +3.*pg(5)
     *	  +15.*pg(6) -6.*pg(7)-12.*pg(8) 
	  psi8722= -1.*pg(1) -1.*pg(2) -3.*pg(3) -3.*pg(4) +1.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +3.*pg(8) 
	  psi8723= -4.*pg(1) -4.*pg(2) -2.*pg(3) -2.*pg(4) -2.*pg(5)
     *	   -2.*pg(6) +8.*pg(7) +8.*pg(8) 
	  psi8733= -1.*pg(1) -1.*pg(2) +1.*pg(3) +1.*pg(4) -3.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +3.*pg(8) 
        da(8,7)=c11*dk11(7)*psi8711+c12*dk12(7)*psi8712
     *         +c13*dk13(7)*psi8713+c22*dk22(7)*psi8722
     *         +c23*dk23(7)*psi8723+c33*dk33(7)*psi8733

	  psi8811= +1.*pg(1) -1.*pg(2) -3.*pg(3) +3.*pg(4) +3.*pg(5)
     *	   -3.*pg(6) -9.*pg(7) +9.*pg(8) 
	  psi8812= +2.*pg(1) +4.*pg(2)+12.*pg(3) +6.*pg(4) -8.*pg(5)
     *	   +2.*pg(6) +6.*pg(7)-24.*pg(8) 
	  psi8813= +2.*pg(1) +4.*pg(2) +2.*pg(3) -8.*pg(4) +6.*pg(5)
     *	  +12.*pg(6) +6.*pg(7)-24.*pg(8) 
	  psi8822= -3.*pg(1) -1.*pg(2) -3.*pg(3) -9.*pg(4) +3.*pg(5)
     *	   +1.*pg(6) +3.*pg(7) +9.*pg(8) 
	  psi8823=-12.*pg(1) -4.*pg(2) -2.*pg(3) -6.*pg(4) -6.*pg(5)
     *	   -2.*pg(6) +8.*pg(7)+24.*pg(8) 
	  psi8833= -3.*pg(1) -1.*pg(2) +1.*pg(3) +3.*pg(4) -9.*pg(5)
     *	   -3.*pg(6) +3.*pg(7) +9.*pg(8) 
        da(8,8)=c11*dk11(8)*psi8811+c12*dk12(8)*psi8812
     *         +c13*dk13(8)*psi8813+c22*dk22(8)*psi8822
     *         +c23*dk23(8)*psi8823+c33*dk33(8)*psi8833

	 endif						   
C-----------------------------End of Newton-Raphson---------------------

C----   compute the gravity term Fij 
        C13=W2*W3/72.
        C23=W3*W1/72.
        C33=W1*W2/72.
C-------------------------------Fxz---------------------------------------
        F1(1)=-C13*(4.*XZK(1)+4.*XZK(2)+2.*XZK(3)+2.*XZK(4)+2.*XZK(5)+
     *        2.*XZK(6)+XZK(7)+XZK(8))
        F1(2)=-F1(1)
        F1(3)=C13*(2.*XZK(1)+2.*XZK(2)+4.*XZK(3)+4.*XZK(4)+XZK(5)+
     *        XZK(6)+2.*XZK(7)+2.*XZK(8))
        F1(4)=-F1(3)
        F1(5)=-C13*(2.*XZK(1)+2.*XZK(2)+XZK(3)+XZK(4)+4.*XZK(5)+
     *        4.*XZK(6)+2.*XZK(7)+2.*XZK(8))
        F1(6)=-F1(5)
        F1(7)=C13*(XZK(1)+XZK(2)+2.*XZK(3)+2.*XZK(4)+2.*XZK(5)+
     *        2.*XZK(6)+4.*XZK(7)+4.*XZK(8))
        F1(8)=-F1(7)
C------------------------------Fyz---------------------------------------
        F2(1)=-C23*(4.*YZK(1)+2.*YZK(2)+YZK(3)+2.*YZK(4)+4.*YZK(5)+
     *        2.*YZK(6)+YZK(7)+2.*YZK(8))
        F2(2)=-C23*(2.*YZK(1)+4.*YZK(2)+2.*YZK(3)+YZK(4)+2.*YZK(5)+
     *        4.*YZK(6)+2.*YZK(7)+YZK(8))
        F2(3)=-C23*(YZK(1)+2.*YZK(2)+4.*YZK(3)+2.*YZK(4)+YZK(5)+
     *        2.*YZK(6)+4.*YZK(7)+2.*YZK(8))
        F2(4)=-C23*(2.*YZK(1)+YZK(2)+2.*YZK(3)+4.*YZK(4)+2.*YZK(5)+
     *        YZK(6)+2.*YZK(7)+4.*YZK(8))
        F2(5)=-F2(1)
        F2(6)=-F2(2)
        F2(7)=-F2(3)
        F2(8)=-F2(4)
C -------------------------Fzz--------------------------------------------
        F3(1)=-C33*(4.*ZZK(1)+2.*ZZK(2)+2.*ZZK(3)+4.*ZZK(4)+2.*ZZK(5)+
     *        ZZK(6)+ZZK(7)+2.*ZZK(8))
        F3(2)=-C33*(2.*ZZK(1)+4.*ZZK(2)+4.*ZZK(3)+2.*ZZK(4)+ZZK(5)+
     *        2.*ZZK(6)+2.*ZZK(7)+ZZK(8))
        F3(3)=-F3(2)
        F3(4)=-F3(1)
        F3(5)=-C33*(2.*ZZK(1)+ZZK(2)+ZZK(3)+2.*ZZK(4)+4.*ZZK(5)+
     *        2.*ZZK(6)+2.*ZZK(7)+4.*ZZK(8))
        F3(6)=-C33*(ZZK(1)+2.*ZZK(2)+2.*ZZK(3)+ZZK(4)+2.*ZZK(5)+
     *        4.*ZZK(6)+4.*ZZK(7)+2.*ZZK(8))
        F3(7)=-F3(6)
        F3(8)=-F3(5)
        DO 230 I=1,8
 230    F1(I)=F1(I)+F2(I)+F3(I)


C---------------------------------Newton-Raphson Scheme--------------------
       if(itschm.EQ.2) then
C--   compute the derivative of fij wrt psi at each node of the element

	  df(1,1)=-4*c13*dk13(1)-4*c23*dk23(1)-4*c33*dk33(1) 
	  df(2,1)=+4*c13*dk13(1)-2*c23*dk23(1)-2*c33*dk33(1) 
	  df(3,1)=+2*c13*dk13(1)-1*c23*dk23(1)+2*c33*dk33(1) 
	  df(4,1)=-2*c13*dk13(1)-2*c23*dk23(1)+4*c33*dk33(1) 
	  df(5,1)=-2*c13*dk13(1)+4*c23*dk23(1)-2*c33*dk33(1) 
	  df(6,1)=+2*c13*dk13(1)+2*c23*dk23(1)-1*c33*dk33(1) 
	  df(7,1)=+1*c13*dk13(1)+1*c23*dk23(1)+1*c33*dk33(1) 
	  df(8,1)=-1*c13*dk13(1)+2*c23*dk23(1)+2*c33*dk33(1) 

	  df(1,2)=-4*c13*dk13(2)-2*c23*dk23(2)-2*c33*dk33(2) 
	  df(2,2)=+4*c13*dk13(2)-4*c23*dk23(2)-4*c33*dk33(2) 
	  df(3,2)=+2*c13*dk13(2)-2*c23*dk23(2)+4*c33*dk33(2) 
	  df(4,2)=-2*c13*dk13(2)-1*c23*dk23(2)+2*c33*dk33(2) 
	  df(5,2)=-2*c13*dk13(2)+2*c23*dk23(2)-1*c33*dk33(2) 
	  df(6,2)=+2*c13*dk13(2)+4*c23*dk23(2)-2*c33*dk33(2) 
	  df(7,2)=+1*c13*dk13(2)+2*c23*dk23(2)+2*c33*dk33(2) 
	  df(8,2)=-1*c13*dk13(2)+1*c23*dk23(2)+1*c33*dk33(2) 

	  df(1,3)=-2*c13*dk13(3)-1*c23*dk23(3)-2*c33*dk33(3) 
	  df(2,3)=+2*c13*dk13(3)-2*c23*dk23(3)-4*c33*dk33(3) 
	  df(3,3)=+4*c13*dk13(3)-4*c23*dk23(3)+4*c33*dk33(3) 
	  df(4,3)=-4*c13*dk13(3)-2*c23*dk23(3)+2*c33*dk33(3) 
	  df(5,3)=-1*c13*dk13(3)+1*c23*dk23(3)-1*c33*dk33(3) 
	  df(6,3)=+1*c13*dk13(3)+2*c23*dk23(3)-2*c33*dk33(3) 
	  df(7,3)=+2*c13*dk13(3)+4*c23*dk23(3)+2*c33*dk33(3) 
	  df(8,3)=-2*c13*dk13(3)+2*c23*dk23(3)+1*c33*dk33(3) 

	  df(1,4)=-2*c13*dk13(4)-2*c23*dk23(4)-4*c33*dk33(4) 
	  df(2,4)=+2*c13*dk13(4)-1*c23*dk23(4)-2*c33*dk33(4) 
	  df(3,4)=+4*c13*dk13(4)-2*c23*dk23(4)+2*c33*dk33(4) 
	  df(4,4)=-4*c13*dk13(4)-4*c23*dk23(4)+4*c33*dk33(4) 
	  df(5,4)=-1*c13*dk13(4)+2*c23*dk23(4)-2*c33*dk33(4) 
	  df(6,4)=+1*c13*dk13(4)+1*c23*dk23(4)-1*c33*dk33(4) 
	  df(7,4)=+2*c13*dk13(4)+2*c23*dk23(4)+1*c33*dk33(4) 
	  df(8,4)=-2*c13*dk13(4)+4*c23*dk23(4)+2*c33*dk33(4) 

	  df(1,5)=-2*c13*dk13(5)-4*c23*dk23(5)-2*c33*dk33(5) 
	  df(2,5)=+2*c13*dk13(5)-2*c23*dk23(5)-1*c33*dk33(5) 
	  df(3,5)=+4*c13*dk13(5)-1*c23*dk23(5)+1*c33*dk33(5) 
	  df(4,5)=-4*c13*dk13(5)-2*c23*dk23(5)+2*c33*dk33(5) 
	  df(5,5)=-1*c13*dk13(5)+4*c23*dk23(5)-4*c33*dk33(5) 
	  df(6,5)=+1*c13*dk13(5)+2*c23*dk23(5)-2*c33*dk33(5) 
	  df(7,5)=+2*c13*dk13(5)+1*c23*dk23(5)+2*c33*dk33(5) 
	  df(8,5)=-2*c13*dk13(5)+2*c23*dk23(5)+4*c33*dk33(5) 

	  df(1,6)=-2*c13*dk13(6)-2*c23*dk23(6)-1*c33*dk33(6) 
	  df(2,6)=+2*c13*dk13(6)-4*c23*dk23(6)-2*c33*dk33(6) 
	  df(3,6)=+4*c13*dk13(6)-2*c23*dk23(6)+2*c33*dk33(6) 
	  df(4,6)=-4*c13*dk13(6)-1*c23*dk23(6)+1*c33*dk33(6) 
	  df(5,6)=-1*c13*dk13(6)+2*c23*dk23(6)-2*c33*dk33(6) 
	  df(6,6)=+1*c13*dk13(6)+4*c23*dk23(6)-4*c33*dk33(6) 
	  df(7,6)=+2*c13*dk13(6)+2*c23*dk23(6)+4*c33*dk33(6) 
	  df(8,6)=-2*c13*dk13(6)+1*c23*dk23(6)+2*c33*dk33(6) 

	  df(1,7)=-1*c13*dk13(7)-1*c23*dk23(7)-1*c33*dk33(7) 
	  df(2,7)=+1*c13*dk13(7)-2*c23*dk23(7)-2*c33*dk33(7) 
	  df(3,7)=+2*c13*dk13(7)-4*c23*dk23(7)+2*c33*dk33(7) 
	  df(4,7)=-2*c13*dk13(7)-2*c23*dk23(7)+1*c33*dk33(7) 
	  df(5,7)=-2*c13*dk13(7)+1*c23*dk23(7)-2*c33*dk33(7) 
	  df(6,7)=+2*c13*dk13(7)+2*c23*dk23(7)-4*c33*dk33(7) 
	  df(7,7)=+4*c13*dk13(7)+4*c23*dk23(7)+4*c33*dk33(7) 
	  df(8,7)=-4*c13*dk13(7)+2*c23*dk23(7)+2*c33*dk33(7) 

	  df(1,8)=-1*c13*dk13(8)-2*c23*dk23(8)-2*c33*dk33(8) 
	  df(2,8)=+1*c13*dk13(8)-1*c23*dk23(8)-1*c33*dk33(8) 
	  df(3,8)=+2*c13*dk13(8)-2*c23*dk23(8)+1*c33*dk33(8) 
	  df(4,8)=-2*c13*dk13(8)-4*c23*dk23(8)+2*c33*dk33(8) 
	  df(5,8)=-2*c13*dk13(8)+2*c23*dk23(8)-4*c33*dk33(8) 
	  df(6,8)=+2*c13*dk13(8)+1*c23*dk23(8)-2*c33*dk33(8) 
	  df(7,8)=+4*c13*dk13(8)+2*c23*dk23(8)+2*c33*dk33(8) 
	  df(8,8)=-4*c13*dk13(8)+4*c23*dk23(8)+4*c33*dk33(8) 

	 endif    !End if for the NR
C---------------------End of Newton-Raphson Scheme------------------------

      ENDIF     !THIS IS THE END FOR IF for checking RECTANGULAR ELEMENT
	
     
      DO 240 I=2,NUS
      DO 240 J=1,I-1
 240  AXX(I,J)=AXX(J,I)
 


C---- construct element RHS and LHS (ER & EL) matrices-------------
C
C        steady state flow portion
C
C------------------------------------------------------------------                                 

 18   CONTINUE

	if(itschm.eq.1) then	  !Picard
        DO I=1,NUS
c         ER(I)=-F1(I)							   !Gravity term
         DO J=1,NUS
          ER(I)=ER(I)+XI2*AXX(I,J)*P1(NG(J))
          EL(I,J)=EL(I,J)+XI1*AXX(I,J)
		AXX(I,J)=0.
         enddo
	    er(i)=er(i)-f1(i)
	  enddo

      else		              !Newton-Raphson
	  do i=1,nus
	   do j=1,nus
          er(I)=er(I)-Axx(I,J)*PG(J)
          el(I,J)=el(I,J)+Axx(I,J)+DA(I,J)+DF(I,J)
          AXX(I,J)=0.
 	   enddo
	    er(i)=er(i)-f1(i)
	  enddo
	endif

      IF(KSTDY.EQ.1) GO TO 19	  !steady flow goes to 19

C----------------------------------------------------------------------
C                           Transient Flow 
C                  ADD TERMS,Bij,TO FORMULATE TRANSIENT FLOW
C----------------------------------------------------------------------
c#######################################################################
c     added by tty
      if(NUS.EQ.4) THEN
C----   formulate the Bij matrix for tetrahedron element (stored in A)
C----   using a lumped scheme 
         CB=VOL/20.0/dt
	   if (itschm.eq.1) then                     !picard iteration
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
	    else                                       !Newton-Raphson
		 wce=wcs(m)-wcr(m)
		 do i=1,nus
C---- check the pressure at the current time level,p.
			if(p(ng(i)).ge.0.) then					!saturated
				storenow=ss(m)*p(ng(i))+wcs(m)
			else   
	            storenow=se(p(ng(i)),m)*wce+wcr(m)	!unsaturated
			endif
C---- check the pressure at the previous time level,p1.
			if(p1(ng(i)).ge.0.) then				 !saturated
				storeprev=ss(m)*p1(ng(i))+wcs(m)
			else
	            storeprev=se(p1(ng(i)),m)*wce+wcr(m) !unsaturated
			endif
	            cstore = storenow-storeprev  !change in storage at this node over a delt t
		        axx(i,i)=cb*5.0*cstore
		   enddo 
	    endif

C--   compute the derivative of Bij wrt psi at each node of the element
          IF(ITSchm.EQ.2) THEN
			do i=1,nus
			   da(i,i)=cb*5.0*(cg(i)+iwet*ss(m)) !cg = dtheta/dpsi add Ss to stablize the solution
	        enddo
	    ENDIF
 
c#########################################################################
      ELSEIF(NUS.EQ.6) THEN         !TRIANGULAR ELEMENTS
C----   formulate the Bij matrix for triangular prism element (stored in A)
C----   using a lumped scheme
          CB=AREA*W2/72./DT
		if (itschm .eq. 1) then !picard iteration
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
		
	    else !NR iteration added by Junfeng
		wce=wcs(m)-wcr(m)
		 do i=1,nus
C---- check the pressure at the current time level,p.
			if(p(ng(i)).ge.0.) then					!saturated
				storenow=ss(m)*p(ng(i))+wcs(m)
			else   
	            storenow=se(p(ng(i)),m)*wce+wcr(m)	!unsaturated
			endif
C---- check the pressure at the previous time level,p1.
			if(p1(ng(i)).ge.0.) then				 !saturated
				storeprev=ss(m)*p1(ng(i))+wcs(m)
			else
	            storeprev=se(p1(ng(i)),m)*wce+wcr(m) !unsaturated
			endif
	            cstore = storenow-storeprev  !change in storage at this node over a delt t
		        axx(i,i)=cb*12.0*cstore
		   enddo 
		endif

C--   compute the derivative of Bij wrt psi at each node of the element
          IF(ITSchm.EQ.2) THEN
			do i=1,nus
			   da(i,i)=cb*12.0*(cg(i)+iwet*ss(m)) !cg = dtheta/dpsi add Ss to stablize the solution
	        enddo
	    ENDIF

      
	ELSE			            ! RETANGULAR ELEMENTS
C----   formulate the Bij matrix for rectangular element (stored in A)
     
          CB=VOL/216./DT
	    if (itschm.eq.1) then        
		             !picard iteration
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
	    
****************ADDED BY TTYAN**************
		  if(IWET.EQ.1) THEN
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
**************END OF REVISION BY TTYAN******

	    else                                       !Newton-Raphson
		wce=wcs(m)-wcr(m)
		 do i=1,nus
C---- check the pressure at the current time level,p.
			if(p(ng(i)).ge.0.) then					!saturated
				storenow=ss(m)*p(ng(i))+wcs(m)
			else   
	            storenow=se(p(ng(i)),m)*wce+wcr(m)	!unsaturated
			endif
C---- check the pressure at the previous time level,p1.
			if(p1(ng(i)).ge.0.) then				 !saturated
				storeprev=ss(m)*p1(ng(i))+wcs(m)
			else
	            storeprev=se(p1(ng(i)),m)*wce+wcr(m) !unsaturated
			endif
	            cstore = storenow-storeprev  !change in storage at this node over a delt t
		        axx(i,i)=cb*27.0*cstore
		   enddo 
	    endif

C--   compute the derivative of Bij wrt psi at each node of the element
          IF(ITSchm.EQ.2) THEN
			do i=1,nus
			   da(i,i)=cb*27.0*(cg(i)+iwet*ss(m))!  cg = dtheta/dpsi add Ss to stablize the solution
	        enddo
	    ENDIF
    	
      ENDIF	                      !End of Bij
C----------------------------------------------------------------------------------------


C------     Add transient terms to the steady flow ELEMENT MATRICES

      DO 280 I=2,NUS
      DO 280 J=1,I-1
 280  AXX(I,J)=AXX(J,I)

      if(ITSchm.EQ.1) THEN						 !Picard
        do I=1,NUS
          do J=1,NUS
 	     ER(I)=ER(I)+AXX(I,J)*P1(NG(J))
           EL(I,J)=EL(I,J)+AXX(I,J)
  	    enddo
	  enddo
      else										 !Netwon-Raphson
        do i=1,nus
	    ER(I)=ER(I)-AXX(I,i)
          EL(I,i)=EL(I,i)+da(i,i)
	  enddo
      endif

C---------------------------------------------------------------------
C     Assemble the element matrix into global Left and Right matrices
C					   GLOBAL MATRICES
C---------------------------------------------------------------------
  19  DO 300 I=1,NUS
      IN=NG(I)
      DO 310 J=1,NUS
      JN=NG(J)
      DO 320 K=1,NT(IN)
      IF(NCONCT(IN,K).EQ.JN) THEN
        CL(IN,K)=CL(IN,K)+EL(I,J)
        GO TO 310
      ENDIF
 320  CONTINUE
 310  CONTINUE
 300  CR(IN)=CR(IN)+ER(I)

C------------------------------------------------------------------------------------
C ---               END OF MAIN ELEMENT LOOP
C------------------------------------------------------------------------------------
 
 30   CONTINUE     !end of main element loop


C---- find the flux and (if the solution has converged) the mass balance error
	if (ICONV==1) then
          call addfluxboun(CR,CC,nnode,q,nodmat,p,x,y,z,KODE,nelem)
      DO 350 I=1,NNODE
      SUM=0.
      DO 360 J=1,NT(I)
      NJ=NCONCT(I,J)
 360  SUM=SUM+CL(I,J)*P(NJ)
	IF(KODE(I).GT.0) then
c***********************************************************************
c	This is modified by Ming Ye on 7/11/02 to calculate mass balance
		if(itschm.eq.1) then
			FLUX(I)=SUM-CR(I)		!Picard 
		else
			flux(i)=-cr(i)			!Netwon-Raphson
		endif
c****************End of modification**************************************
	endif
      !IF(ICONV.EQ.1) THEN
        CR(I)=P(I)-P1(I)
        QTOT=QTOT+FLUX(I)*DT
c*************************************************************************
c	This is modified by Ming Ye on 7/11/02 to calculate the inflow and outflow
	  if(flux(i).gt.0.0) then
		qin=qin+flux(i)*dt
	  else
		qout=qout+flux(i)*dt
	  endif
c********************End of modification**********************************
      !ENDIF
 350  CONTINUE
c***************if the solution is converged,count the source term*******
	!if(iconv.eq.1) then
!      IF(IDS.GT.0) THEN
C---- add the flow from source/sink 
        DO 370 I=1,NSRC
c**************************************************************************
c	This is modified by Ming Ye to calculate inflow and outflow
	  if(qsrc(i).gt.0) then
		qin=qin+qsrc(i)*dt
	  else
          qout=qout+qsrc(i)*dt
	  endif
c********************End of nodification************************************	  	  		
 370    QTOT=QTOT+QSRC(I)*DT
	endif
!      ENDIF
		
      RETURN
      END						   !end of subroutine matrix


	!add steady state source term
	subroutine SteadySource(CR,nsrc,nelsrc,qsrc,nnode)
	implicit none
	!dummy variables
	integer nsrc,nnode
	integer nelsrc(nsrc)
	real*8 CR(nnode)
	real*8 qsrc(nsrc)

	!local variables
	integer j,k,n,nus,nods
      DO  J=1,NSRC
		NODS=nelsrc(J)
		CR(NODS)=CR(NODS)+QSRC(J)
	enddo
	return
      end
      
      
	!add flux and unit gradient boundary
	subroutine addfluxboun(CR,CC,nnode,q,nodmat,pms,x,y,z,KODE,nelem)
	use material
	implicit none
	!dummy variables
	integer nnode,nelem
	real*8 cr(nnode)
	real*8 q(nnode),pms(nnode)
	integer nodmat(nelem,9),KODE(nnode)
	real*8 x(nnode),y(nnode),z(nnode)
	real*8 CC(NELEM,3,3),flux(nnode)

	!local variables
	integer n,M,nus,I,IWET
	integer ng(8)
	real*8 XXK(8),XYK(8),XZK(8),YYK(8),YZK(8),ZZK(8)
	real*8 pg(8)
	real*8 PK11,PK22,PK33
	integer IFACE,NA,NB,NC,ND,N1,N2,N3,N4
	real*8 W1,W2,W3,AREA,S123,AR
	real*8 D23,D13,D12
	real*8 CI(3),BI(3)

	!function defintion
	real*8 xk,xcm


	flux=0.0

      DO 30 N=1,NELEM
		M=NODMAT(N,9)
		NUS=8
		!IF(NODMAT(N,7).EQ.0) NUS=6
		!IF(NODMAT(N,5).EQ.0) NUS=4  !ADDED BY Junfeng
          IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
          IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
		DO I=1,NUS
			! NG is the global node number
			NG(I)=NODMAT(N,I)
		enddo
		IWET=0
		DO 50 I=1,NUS
			PG(I)=pms(NG(I))
C---- determine the principal unsaturated conductivity PK11,PK22 and PK33
C---- and the moisture capacity term CG(K)
			IF(PG(I).GE.0.) THEN
C---- if this node is saturated
				PK11=SATK(1,M)
				PK22=SATK(2,M)
				PK33=SATK(3,M)
				IWET=1
			ELSE
C---- if the node is unsaturated
		        PK11=XK(PG(I),M,1)
		        PK22=XK(PG(I),M,2)
		        PK33=XK(PG(I),M,3)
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
 50		ZZK(I)=PK11*CC(N,3,1)*CC(N,3,1)+PK22*CC(N,3,2)*CC(N,3,2)+
     *       PK33*CC(N,3,3)*CC(N,3,3)
 

C------include flux boundary  condition
c*************added by ttyan********** 
      if(nus.eq.4) then  !tetrahedrom element
	do 249 iface=1,4
	go to (21,22,23,24) iface
21    NA=2
      NB=3 
	NC=4
	GO TO 25
22    NA=1
      NB=3
	NC=4
	GO TO 25
23    NA=1
      NB=2
	NC=4
	GO TO 25
24    NA=1
      NB=2
      NC=3
	GO TO 25

25    N1=NG(NA)
      N2=NG(NB)
      N3=NG(NC)
      D12=SQRT((X(N1)-X(N2))**2+(Y(N1)-Y(N2))**2+(Z(N1)-Z(N2))**2)
      D23=SQRT((X(N2)-X(N3))**2+(Y(N2)-Y(N3))**2+(Z(N2)-Z(N3))**2)
	D13=SQRT((X(N1)-X(N3))**2+(Y(N1)-Y(N3))**2+(Z(N1)-Z(N3))**2)
	S123=(D12+D23+D13)/2
	AR=SQRT(S123*(S123-D12)*(S123-D23)*(S123-D13))
	ar=ar/12.
	   IF(KODE(N1).EQ.-1.AND.KODE(N2).EQ.-1.AND.KODE(N3).EQ.-1) THEN
           FLUX(N1)=FLUX(N1)-AR*(2.*ZZK(NA)+ZZK(NB)+ZZK(NC))
           FLUX(N2)=FLUX(N2)-AR*(ZZK(NA)+2.*ZZK(NB)+ZZK(NC))
           FLUX(N3)=FLUX(N3)-AR*(ZZK(NA)+ZZK(NB)+2.*ZZK(NC))
         ELSE
	    IF(Q(N1)*Q(N2)*Q(N3).EQ.0.0) GO TO 249
           FLUX(N1)=FLUX(N1)+AR*(2.*Q(N1)+Q(N2)+Q(N3))
           FLUX(N2)=FLUX(N2)+AR*(Q(N1)+2.*Q(N2)+Q(N3))
           FLUX(N3)=FLUX(N3)+AR*(Q(N1)+Q(N2)+2.*Q(N3))

         ENDIF
249	continue

c**********end of revision by ttyan***
	
	elseIF(NUS.EQ.6) THEN ! triangular element
	  call prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)	  
        DO 250 IFACE=1,5
        GO TO (1,2,3,4,5) IFACE
  1     NA=1
        NB=2
        NC=3
        GO TO 6
  2     NA=4
        NB=5
        NC=6
        GO TO 6
  3     NA=1
        NB=4
        NC=5
        ND=2
        GO TO 7
  4     NA=2
        NB=5
        NC=6
        ND=3
        GO TO 7
  5     NA=3
        NB=6
        NC=4
        ND=1
        GO TO 7
  6     N1=NG(NA)
        N2=NG(NB)
        N3=NG(NC)
        AR=AREA/12.
        IF(KODE(N1).EQ.-1.AND.KODE(N2).EQ.-1.AND.KODE(N3).EQ.-1) THEN
          FLUX(N1)=FLUX(N1)-AR*(2.*ZZK(NA)+ZZK(NB)+ZZK(NC))
          FLUX(N2)=FLUX(N2)-AR*(ZZK(NA)+2.*ZZK(NB)+ZZK(NC))
          FLUX(N3)=FLUX(N3)-AR*(ZZK(NA)+ZZK(NB)+2.*ZZK(NC))
        ELSE
          IF(Q(N1)*Q(N2)*Q(N3).EQ.0.0) GO TO 250
          FLUX(N1)=FLUX(N1)+AR*(2.*Q(N1)+Q(N2)+Q(N3))
          FLUX(N2)=FLUX(N2)+AR*(Q(N1)+2.*Q(N2)+Q(N3))
          FLUX(N3)=FLUX(N3)+AR*(Q(N1)+Q(N2)+2.*Q(N3))
        ENDIF
        GO TO 250
  7     N1=NG(NA)
        N2=NG(NB)
        N3=NG(NC)
        N4=NG(ND)
        AR=W2*SQRT((X(N1)-X(N4))*(X(N1)-X(N4))+(Z(N1)-Z(N4))*
     *     (Z(N1)-Z(N4)))/36.
        IF(KODE(N1).EQ.-1.AND.KODE(N2).EQ.-1.AND.KODE(N3).EQ.-1.AND.
     *     KODE(N4).EQ.-1) THEN
          FLUX(N1)=FLUX(N1)-AR*(4.*ZZK(NA)+2.*ZZK(NB)+ZZK(NC)+
     *                          2.*ZZK(ND))
          FLUX(N2)=FLUX(N2)-AR*(2.*ZZK(NA)+4.*ZZK(NB)+2.*ZZK(NC)+
     *                          ZZK(ND))
          FLUX(N3)=FLUX(N3)-AR*(ZZK(NA)+2.*ZZK(NB)+4.*ZZK(NC)+
     *                          2.*ZZK(ND))
          FLUX(N4)=FLUX(N4)-AR*(2.*ZZK(NA)+ZZK(NB)+2.*ZZK(NC)+
     *                          4.*ZZK(ND))
        ELSE
          IF(Q(N1)*Q(N2)*Q(N3)*Q(N4).EQ.0.0) GO TO 250
          FLUX(N1)=FLUX(N1)+AR*(4.*Q(N1)+2.*Q(N2)+Q(N3)+2.*Q(N4))
          FLUX(N2)=FLUX(N2)+AR*(2.*Q(N1)+4.*Q(N2)+2.*Q(N3)+Q(N4))
          FLUX(N3)=FLUX(N3)+AR*(Q(N1)+2.*Q(N2)+4.*Q(N3)+2.*Q(N4))
          FLUX(N4)=FLUX(N4)+AR*(2.*Q(N1)+Q(N2)+2.*Q(N3)+4.*Q(N4))
        ENDIF
 250    CONTINUE
 
 
      ELSE  !rectangular element
        W1=X(NG(2))-X(NG(1))
        W2=Y(NG(5))-Y(NG(1))
        W3=Z(NG(4))-Z(NG(1))
       DO 260 IFACE=1,6
        GO TO (11,12,13,14,15,16) IFACE
 11     NA=4
        NB=3
        NC=7
        ND=8
        AR=W1*W2/36.
        GO TO 17
 12     NA=1
        NB=5
        NC=6
        ND=2
        AR=W1*W2/36.
        GO TO 17
 13     NA=2
        NB=6
        NC=7
        ND=3
        AR=W2*W3/36.
        GO TO 17
 14     NA=5
        NB=1
        NC=4
        ND=8
        AR=W2*W3/36.
        GO TO 17
 15     NA=1
        NB=2
        NC=3
        ND=4
        AR=W3*W1/36.
        GO TO 17
 16     NA=6
        NB=5
        NC=8
        ND=7
        AR=W3*W1/36.
 17     N1=NG(NA)
        N2=NG(NB)
        N3=NG(NC)
        N4=NG(ND)
        IF(KODE(N1).EQ.-1.AND.KODE(N2).EQ.-1.AND.KODE(N3).EQ.-1.AND.
     *     KODE(N4).EQ.-1) THEN
          FLUX(N1)=FLUX(N1)-AR*(4.*ZZK(NA)+2.*ZZK(NB)+ZZK(NC)+
     *                          2.*ZZK(ND))
          FLUX(N2)=FLUX(N2)-AR*(2.*ZZK(NA)+4.*ZZK(NB)+2.*ZZK(NC)+
     *                          ZZK(ND))
          FLUX(N3)=FLUX(N3)-AR*(ZZK(NA)+2.*ZZK(NB)+4.*ZZK(NC)+
     *                          2.*ZZK(ND))
          FLUX(N4)=FLUX(N4)-AR*(2.*ZZK(NA)+ZZK(NB)+2.*ZZK(NC)+
     *                          4.*ZZK(ND))
        ELSE
          IF(Q(N1)*Q(N2)*Q(N3)*Q(N4).EQ.0.0) GO TO 260
          FLUX(N1)=FLUX(N1)+AR*(4.*Q(N1)+2.*Q(N2)+Q(N3)+2.*Q(N4))
          FLUX(N2)=FLUX(N2)+AR*(2.*Q(N1)+4.*Q(N2)+2.*Q(N3)+Q(N4))
          FLUX(N3)=FLUX(N3)+AR*(Q(N1)+2.*Q(N2)+4.*Q(N3)+2.*Q(N4))
          FLUX(N4)=FLUX(N4)+AR*(2.*Q(N1)+Q(N2)+2.*Q(N3)+4.*Q(N4))
        ENDIF
 260    CONTINUE
 
      ENDIF
30	continue
C-------add flux terms to right vector
      DO  I=1,NNODE
		CR(I)=CR(I)+FLUX(I)
	enddo
	
	!flux set back to zeor
	flux=0.0

C-----endo of flux boundary condition
	return
	end
      
C**********************************************************************
C--  This subroutine computes the velocity at all nodes and also the 
C--  influx at the boundary nodes
C**********************************************************************

	Subroutine influx3D(AQ,CC,EPS,KODE,LOC,MBAND,NC,ND,NELEM,NNODE,
     *           NODMAT,NT,P,Q1,Q2,Q3,X,Y,Z,ForParaFlag,nprocs,myrank) 
	use material
	implicit none
      include 'mpif.h'
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend

	!Dummy varianbes
	integer NELEM,NNODE,MBAND
	real*8 EPS
      real*8 CC(NELEM,3,3)
	integer KODE(NNODE),LOC(NNODE),NC(NNODE,MBAND),ND(NNODE)
	integer NODMAT(NELEM,9),NT(NNODE)
	real*8 p(nnode),x(nnode),y(nnode),z(nnode)
	real*8 q1(nnode),q2(nnode),q3(nnode)
      real*8 q1D(nnode),q2D(nnode),q3D(nnode)
      real*8 epsd
	!local variables
	real*8 AQ(NNODE,MBAND),BQ1(NNODE),BQ2(NNODE),BQ3(NNODE)

	real*8 EAQ(8,8),EB1(8),EB2(8),EB3(8),E1(8,8),E2(8,8),E3(8,8)
	real*8 BI(3),CI(3)
	integer NG(8)
	integer I,N,M,J,NUS,K,IN
	real*8 PAV,PK11AV,PK22AV,PK33AV
	real*8 XXKAV,XYKAV,XZKAV,YYKAV,YZKAV,ZZKAV,AREA
	real*8 CXX,CXY,CXZ,CYY,CYZ,CZZ
	real*8 w2,CA,W1,W3
	real*8 xk
      
	real*8 a(4),b(4),c(4),d(4),vol !tetrahedron parameters
      
      REAL*8 Dec(Nnode,Mband),Pvc(Nnode),Qvc(Nnode),
     & Rvc(Nnode),Svc(Nnode),Xvc(Nnode)
      EXTERNAL :: printmessage
      
      real*8 time_start,time_end
      
      ! Forward solver parallel
      integer ForParaFlag
	
      
	epsd=eps

      !DO I=1,NNODE
	!    BQ1(I)=0.
	!    BQ2(I)=0.
      !    BQ3(I)=0.
      !enddo
      !DO J=1,MBAND
      !    DO I=1,NNODE
      !        AQ(I,J)=0.
      !    enddo
      !enddo
  	!do i=1,nnode
	!	q1(i)=0.0
	!	q2(i)=0.0
	!	q3(i)=0.0
	!enddo
	BQ1(:)=0.
	BQ2(:)=0.
      BQ3(:)=0.
      AQ(:,:)=0.
      q1(:)=0.0
      q2(:)=0.0
      q3(:)=0.0	

      DO 20 N=1,NELEM
      M=NODMAT(N,9)
C---- determine if this is a triangular or rectangular prism element
      NUS=8
      !IF(NODMAT(N,7).EQ.0) NUS=6
	!IF(nodmat(n,5) == 0) NUS=4
      IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
      IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
C---- initialize  EB(I) array -- BQ element matrix
C----          EAQ(I,J) array -- AQ element matrix.
      PAV=0
      DO 30 I=1,NUS
C---- NG is the global node number
      NG(I)=NODMAT(N,I)
      PAV=PAV+P(NG(I))/NUS
      EB1(I)=0.
      EB2(I)=0.
      EB3(I)=0.
      DO 30 J=1,NUS
 30   EAQ(I,J)=0.
C---- determine the principal unsaturated conductivity PK11,PK22 and PK33
      IF(PAV.GE.0.) THEN
        PK11AV=SATK(1,M)
        PK22AV=SATK(2,M)
        PK33AV=SATK(3,M)
      ELSE
        PK11AV=XK(PAV,M,1)
        PK22AV=XK(PAV,M,2)
        PK33AV=XK(PAV,M,3)
      ENDIF
C---- determine average conductivity tensor (centroid value)
      XXKAV=PK11AV*CC(N,1,1)*CC(N,1,1)+PK22AV*CC(N,1,2)*CC(N,1,2)+
     *      PK33AV*CC(N,1,3)*CC(N,1,3)
      XYKAV=PK11AV*CC(N,1,1)*CC(N,2,1)+PK22AV*CC(N,1,2)*CC(N,2,2)+
     *      PK33AV*CC(N,1,3)*CC(N,2,3)
      XZKAV=PK11AV*CC(N,3,1)*CC(N,1,1)+PK22AV*CC(N,3,2)*CC(N,1,2)+
     *      PK33AV*CC(N,3,3)*CC(N,1,3)
      YYKAV=PK11AV*CC(N,2,1)*CC(N,2,1)+PK22AV*CC(N,2,2)*CC(N,2,2)+
     *      PK33AV*CC(N,2,3)*CC(N,2,3)
      YZKAV=PK11AV*CC(N,2,1)*CC(N,3,1)+PK22AV*CC(N,2,2)*CC(N,3,2)+
     *      PK33AV*CC(N,2,3)*CC(N,3,3)
      ZZKAV=PK11AV*CC(N,3,1)*CC(N,3,1)+PK22AV*CC(N,3,2)*CC(N,3,2)+
     *      PK33AV*CC(N,3,3)*CC(N,3,3)
	IF (NUS == 4) then  !Tetrahedron element added by Junfeng 2008
		call Tetraparameters(x,y,z,ng,a,b,c,d,vol,nnode)
		!element matrix left
		do i=1,nus
			do j=1,nus
				EAQ(i,j)=vol/20.0
				if(i==j) EAQ(i,j)=Vol/10.0
			enddo
		enddo
		!form the right hand term for q1
		EB1(1)=XXKAV*(b(1)*p(ng(1))+b(2)*p(ng(2))+
     +			      b(3)*p(ng(3))+b(4)*p(ng(4)))+
     +		   XYKAV*(c(1)*p(ng(1))+c(2)*p(ng(2))+
     +			      c(3)*p(ng(3))+c(4)*p(ng(4)))+
     +		   XZKAV*(d(1)*p(ng(1))+d(2)*p(ng(2))+
     +			      d(3)*p(ng(3))+d(4)*p(ng(4)))
		EB1(1)=EB1(1)/24.0+XZKAV*vol/4.0
		EB1(2)=EB1(1)
		EB1(3)=EB1(1)
		EB1(4)=EB1(1)

		!form the right hand term for q2
		EB2(1)=XYKAV*(b(1)*p(ng(1))+b(2)*p(ng(2))+
     +			      b(3)*p(ng(3))+b(4)*p(ng(4)))+
     +		   YYKAV*(c(1)*p(ng(1))+c(2)*p(ng(2))+
     +			      c(3)*p(ng(3))+c(4)*p(ng(4)))+
     +		   YZKAV*(d(1)*p(ng(1))+d(2)*p(ng(2))+
     +			      d(3)*p(ng(3))+d(4)*p(ng(4)))
		EB2(1)=EB2(1)/24.0+YZKAV*vol/4.0
		EB2(2)=EB2(1)
		EB2(3)=EB2(1)
		EB2(4)=EB2(1)

		!form the right hand term for q3
		EB3(1)=XZKAV*(b(1)*p(ng(1))+b(2)*p(ng(2))+
     +			      b(3)*p(ng(3))+b(4)*p(ng(4)))+
     +		   YZKAV*(c(1)*p(ng(1))+c(2)*p(ng(2))+
     +			      c(3)*p(ng(3))+c(4)*p(ng(4)))+
     +		   ZZKAV*(d(1)*p(ng(1))+d(2)*p(ng(2))+
     +			      d(3)*p(ng(3))+d(4)*p(ng(4)))
		EB3(1)=EB3(1)/24.0+ZZKAV*vol/4.0
		EB3(2)=EB3(1)
		EB3(3)=EB3(1)
		EB3(4)=EB3(1)
      !----End for Tetrahedron elements
      ELSE IF (NUS.EQ.6) THEN
C----   compute element matrices for triangular element using centroid value
	 call prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)
C----   formulate the Bij matrix and multiply with psi to get B vector
        CXX=W2*XXKAV/36.
        CXY=AREA*XYKAV/24.
        CXZ=W2*XZKAV/36.
        CYY=AREA*YYKAV/24.
        CYZ=W2*YZKAV/36.
        CZZ=W2*ZZKAV/36.
        DO 50 I=1,3
        DO 50 J=1,3
        E1(I,J)=2.*CXX*BI(J)
        E1(I,J+3)=CXX*BI(J)
        E1(I+3,J)=E1(I,J+3)
 50     E1(I+3,J+3)=E1(I,J)
        DO 60 I=1,3
        DO 60 J=1,3
        E2(I,J)=-CXY
        IF(I.EQ.J) E2(I,J)=-2.*CXY
        E2(I,J+3)=-E2(I,J)
        E2(I+3,J)=E2(I,J)
 60     E2(I+3,J+3)=-E2(I,J)
        DO 70 I=1,3
        DO 70 J=1,3
        E3(I,J)=2.*CXZ*BI(J)
        E3(I,J+3)=CXZ*BI(J)
        E3(I+3,J)=E3(I,J+3)
 70     E3(I+3,J+3)=E3(I,J)
        DO 80 I=1,6
        DO 80 J=1,6
 80     EB1(I)=EB1(I)*(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
        DO 90 I=1,3
        DO 90 J=1,3
        E1(I,J)=2.*CXY*BI(J)
        E1(I,J+3)=CXY*BI(J)
        E1(I+3,J)=E1(I,J+3)
 90     E1(I+3,J+3)=E1(I,J)
        DO 100 I=1,3
        DO 100 J=1,3
        E2(I,J)=-CYY
        IF(I.EQ.J) E2(I,J)=-2.*CYY
        E2(I,J+3)=-E2(I,J)
        E2(I+3,J)=E2(I,J)
100     E2(I+3,J+3)=-E2(I,J)
        DO 110 I=1,3
        DO 110 J=1,3
        E3(I,J)=2.*CYZ*BI(J)
        E3(I,J+3)=CYZ*BI(J)
        E3(I+3,J)=E3(I,J+3)
110     E3(I+3,J+3)=E3(I,J)
        DO 120 I=1,6
        DO 120 J=1,6
120     EB2(I)=EB2(I)*(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
        DO 130 I=1,3
        DO 130 J=1,3
        E1(I,J)=2.*CXZ*BI(J)
        E1(I,J+3)=CXZ*BI(J)
        E1(I+3,J)=E1(I,J+3)
130     E1(I+3,J+3)=E1(I,J)
        DO 140 I=1,3
        DO 140 J=1,3
        E2(I,J)=-CXZ
        IF(I.EQ.J) E2(I,J)=-2.*CXZ
        E2(I,J+3)=-E2(I,J)
        E2(I+3,J)=E2(I,J)
140     E2(I+3,J+3)=-E2(I,J)
        DO 150 I=1,3
        DO 150 J=1,3
        E3(I,J)=2.*CZZ*BI(J)
        E3(I,J+3)=CZZ*BI(J)
        E3(I+3,J)=E3(I,J+3)
150     E3(I+3,J+3)=E3(I,J)
        DO 160 I=1,6
        DO 160 J=1,6
160     EB3(I)=EB3(I)*(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
C----   compute the gravity term Ci and add it to the element B vector
        CA=W2*AREA/6.
        DO 170 I=1,6
        EB1(I)=EB1(I)+CA*XZKAV
        EB2(I)=EB2(I)+CA*YZKAV
170     EB3(I)=EB3(I)+CA*ZZKAV
        CA=W2*AREA/72.
        DO 180 I=1,3
        DO 180 J=1,3
        EAQ(I,J+3)=CA
        IF(I.EQ.J) EAQ(I,J+3)=2.*CA
        EAQ(I,J)=2.*EAQ(I,J+3)
        EAQ(I+3,J)=EAQ(I,J+3)
180     EAQ(I+3,J+3)=EAQ(I,J)
      ELSE  !brick elment
C----   compute element matrices for rectangular element using centroid values
        W1=X(NG(2))-X(NG(1))
        W2=Y(NG(5))-Y(NG(1))
        W3=Z(NG(4))-Z(NG(1))
C----   formulate the Bij matrix and multiply with psi to get B vector
        CXX=W2*W3/72.
        CXY=W3*W1/72.
        CXZ=W1*W2/72.
        CYY=CXY
        CYZ=CXZ
        CZZ=CXZ
        E1(1,1)=-4.*CXX*XXKAV
        E1(1,3)=-.5*E1(1,1)
        E1(1,5)=-E1(1,3)
        E1(1,7)=.5*E1(1,3)
        E1(3,1)=-E1(1,3)
        E1(3,3)=-E1(1,1)
        E1(3,5)=-E1(1,7)
        E1(3,7)=E1(1,3)
        E1(5,1)=E1(3,1)
        E1(5,3)=E1(1,7)
        E1(5,5)=E1(1,1)
        E1(5,7)=E1(1,3)
        E1(7,1)=E1(3,5)
        E1(7,3)=E1(1,3)
        E1(7,5)=E1(1,5)
        E1(7,7)=E1(3,3)
        DO 190 I=1,7,2
        DO 190 J=2,8,2
190     E1(I,J)=-E1(I,J-1)
        DO 200 I=2,8,2
        DO 200 J=1,8
200     E1(I,J)=E1(I-1,J)
        DO 210 I=1,4
        DO 210 J=1,4
        E2(I,J)=-2.*XYKAV*CXY
        IF(I.EQ.J) E2(I,J)=2.*E2(I,J)
        IF(ABS(I-J).EQ.2) E2(I,J)=.5*E2(I,J)
        E2(I,J+4)=-E2(I,J)
        E2(I+4,J)=E2(I,J)
210     E2(I+4,J+4)=E2(I,J+4)
        E3(1,1)=-4.*CXZ*XZKAV
        E3(1,2)=.5*E3(1,1)
        E3(1,5)=E3(1,2)
        E3(1,6)=.5*E3(1,5)
        E3(2,1)=E3(1,2)
        E3(2,2)=E3(1,1)
        E3(2,5)=E3(1,6)
        E3(2,6)=E3(1,5)
        E3(5,1)=E3(1,2)
        E3(5,2)=E3(1,6)
        E3(5,5)=E3(1,1)
        E3(5,6)=E3(1,5)
        E3(6,1)=E3(1,6)
        E3(6,2)=E3(1,2)
        E3(6,5)=E3(6,2)
        E3(6,6)=E3(1,1)
        DO 220 I=1,2
        DO 220 J=1,2
        E3(I,5-J)=-E3(I,J)
        E3(I+4,5-J)=-E3(I+4,J)
        E3(I,9-J)=-E3(I,4+J)
220     E3(I+4,9-J)=-E3(I+4,4+J)
        DO 230 I=3,4
        DO 230 J=1,8
        E3(I,J)=E3(5-I,J)
230     E3(I+4,J)=E3(9-I,J)
        DO 240 I=1,8
        DO 240 J=1,8
240     EB1(I)=EB1(I)+(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
        E1(1,1)=-4.*CXY*XYKAV
        E1(1,3)=-.5*E1(1,1)
        E1(1,5)=-E1(1,3)
        E1(1,7)=.5*E1(1,3)
        E1(3,1)=-E1(1,3)
        E1(3,3)=-E1(1,1)
        E1(3,5)=-E1(1,7)
        E1(3,7)=E1(1,3)
        E1(5,1)=E1(3,1)
        E1(5,3)=E1(1,7)
        E1(5,5)=E1(1,1)
        E1(5,7)=E1(1,3)
        E1(7,1)=E1(3,5)
        E1(7,3)=E1(1,3)
        E1(7,5)=E1(1,5)
        E1(7,7)=E1(3,3)
        DO 250 I=1,7,2
        DO 250 J=2,8,2
250     E1(I,J)=-E1(I,J-1)
        DO 260 I=2,8,2
        DO 260 J=1,8
260     E1(I,J)=E1(I-1,J)
        DO 270 I=1,4
        DO 270 J=1,4
        E2(I,J)=-2.*YYKAV*CYY
        IF(I.EQ.J) E2(I,J)=2.*E2(I,J)
        IF(ABS(I-J).EQ.2) E2(I,J)=.5*E2(I,J)
        E2(I,J+4)=-E2(I,J)
        E2(I+4,J)=E2(I,J)
270     E2(I+4,J+4)=E2(I,J+4)
        E3(1,1)=-4.*CYZ*YZKAV
        E3(1,2)=.5*E3(1,1)
        E3(1,5)=E3(1,2)
        E3(1,6)=.5*E3(1,5)
        E3(2,1)=E3(1,2)
        E3(2,2)=E3(1,1)
        E3(2,5)=E3(1,6)
        E3(2,6)=E3(1,5)
        E3(5,1)=E3(1,2)
        E3(5,2)=E3(1,6)
        E3(5,5)=E3(1,1)
        E3(5,6)=E3(1,5)
        E3(6,1)=E3(1,6)
        E3(6,2)=E3(1,2)
        E3(6,5)=E3(6,2)
        E3(6,6)=E3(1,1)
        DO 280 I=1,2
        DO 280 J=1,2
        E3(I,5-J)=-E3(I,J)
        E3(I+4,5-J)=-E3(I+4,J)
        E3(I,9-J)=-E3(I,4+J)
280     E3(I+4,9-J)=-E3(I+4,4+J)
        DO 290 I=3,4
        DO 290 J=1,8
        E3(I,J)=E3(5-I,J)
290     E3(I+4,J)=E3(9-I,J)
        DO 300 I=1,8
        DO 300 J=1,8
300     EB2(I)=EB2(I)+(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
        E1(1,1)=-4.*CXZ*XZKAV
        E1(1,3)=-.5*E1(1,1)
        E1(1,5)=-E1(1,3)
        E1(1,7)=.5*E1(1,3)
        E1(3,1)=-E1(1,3)
        E1(3,3)=-E1(1,1)
        E1(3,5)=-E1(1,7)
        E1(3,7)=E1(1,3)
        E1(5,1)=E1(3,1)
        E1(5,3)=E1(1,7)
        E1(5,5)=E1(1,1)
        E1(5,7)=E1(1,3)
        E1(7,1)=E1(3,5)
        E1(7,3)=E1(1,3)
        E1(7,5)=E1(1,5)
        E1(7,7)=E1(3,3)
        DO 310 I=1,7,2
        DO 310 J=2,8,2
310     E1(I,J)=-E1(I,J-1)
        DO 320 I=2,8,2
        DO 320 J=1,8
320     E1(I,J)=E1(I-1,J)
        DO 330 I=1,4
        DO 330 J=1,4
        E2(I,J)=-2.*YZKAV*CYZ
        IF(I.EQ.J) E2(I,J)=2.*E2(I,J)
        IF(ABS(I-J).EQ.2) E2(I,J)=.5*E2(I,J)
        E2(I,J+4)=-E2(I,J)
        E2(I+4,J)=E2(I,J)
330     E2(I+4,J+4)=E2(I,J+4)
        E3(1,1)=-4.*CZZ*ZZKAV
        E3(1,2)=.5*E3(1,1)
        E3(1,5)=E3(1,2)
        E3(1,6)=.5*E3(1,5)
        E3(2,1)=E3(1,2)
        E3(2,2)=E3(1,1)
        E3(2,5)=E3(1,6)
        E3(2,6)=E3(1,5)
        E3(5,1)=E3(1,2)
        E3(5,2)=E3(1,6)
        E3(5,5)=E3(1,1)
        E3(5,6)=E3(1,5)
        E3(6,1)=E3(1,6)
        E3(6,2)=E3(1,2)
        E3(6,5)=E3(6,2)
        E3(6,6)=E3(1,1)
        DO 340 I=1,2
        DO 340 J=1,2
        E3(I,5-J)=-E3(I,J)
        E3(I+4,5-J)=-E3(I+4,J)
        E3(I,9-J)=-E3(I,4+J)
340     E3(I+4,9-J)=-E3(I+4,4+J)
        DO 350 I=3,4
        DO 350 J=1,8
        E3(I,J)=E3(5-I,J)
350     E3(I+4,J)=E3(9-I,J)
        DO 360 I=1,8
        DO 360 J=1,8
360     EB3(I)=EB3(I)+(E1(I,J)+E2(I,J)+E3(I,J))*P(NG(J))
C----   compute the gravity term and add it to the element B vector
        CA=W1*W2*W3/8.
        DO 370 I=1,8
        EB1(I)=EB1(I)+CA*XZKAV
        EB2(I)=EB2(I)+CA*YZKAV
370     EB3(I)=EB3(I)+CA*ZZKAV
        CA=W1*W2*W3/216.
        DO 380 I=1,4
        DO 380 J=1,4
        EAQ(I,J+4)=2.*CA
        IF(I.EQ.J) EAQ(I,J+4)=4.*CA
        IF(ABS(I-J).EQ.2) EAQ(I,J+4)=CA
        EAQ(I,J)=2.*EAQ(I,J+4)
        EAQ(I+4,J)=EAQ(I,J+4)
380     EAQ(I+4,J+4)=EAQ(I,J)
      ENDIF

!----assemble to global matrix
      DO 390 I=1,NUS
      IN=NG(I)
      DO 400 J=1,NUS
      DO 410 K=1,NT(IN)
      IF(NC(IN,K).EQ.NG(J)) THEN
        AQ(IN,K)=AQ(IN,K)+EAQ(I,J)
        GO TO 400
      ENDIF
410   CONTINUE
400   CONTINUE
390   CONTINUE
      DO 420 I=1,NUS
      IN=NG(I)
      BQ1(IN)=BQ1(IN)-EB1(I)
      BQ2(IN)=BQ2(IN)-EB2(I)
420   BQ3(IN)=BQ3(IN)-EB3(I)
 20   CONTINUE
      
      ! Solve AX=B
      ! Orthomin is faster than ILUCG and AGMG in 3-D model.
      ! Why? yuli
      !
      ! ILUCG and ILUCG90 are identical. Can delete ILUCG90.
      !call cpu_time(time_start)
      if(ForParaFlag==0) then
!      CALL ILUCG(AQ,DEC,BQ1,EPS,LOC,MBAND,NC,ND,NNODE,NT,PVC,QVC,RVC,
!     *           SVC,XVC,Q1,printmessage)
!      CALL ILUCG(AQ,DEC,BQ2,EPS,LOC,MBAND,NC,ND,NNODE,NT,PVC,QVC,RVC,
!     *           SVC,XVC,Q2,printmessage)
!      CALL ILUCG(AQ,DEC,BQ3,EPS,LOC,MBAND,NC,ND,NNODE,NT,PVC,QVC,RVC,
!     *           SVC,XVC,Q3,printmessage) 
      
!	call ILUCG90(AQ,BQ1,EPS,LOC,MBAND,NC,ND,NNODE,NT,Q1)
!	call ILUCG90(AQ,BQ2,EPS,LOC,MBAND,NC,ND,NNODE,NT,Q2)
!	call ILUCG90(AQ,BQ3,EPS,LOC,MBAND,NC,ND,NNODE,NT,Q3)
      
      q1d=q1
      call ILUCG901(AQ,BQ1,EPSd,LOC,MBAND,NC,ND,NNODE,NT,Q1d)
      q2d=q2
      call ILUCG901(AQ,BQ2,EPSd,LOC,MBAND,NC,ND,NNODE,NT,Q2d)
      q3d=q3
      call ILUCG901(AQ,BQ3,EPSd,LOC,MBAND,NC,ND,NNODE,NT,Q3d)
      
      ! AGMG
!      call AGMG(Aq,Bq1,Nc,Mband,Nnode,Eps,Q1d)
!      call AGMG(Aq,Bq2,Nc,Mband,Nnode,Eps,Q2d)
!      call AGMG(Aq,Bq3,Nc,Mband,Nnode,Eps,Q3d)
      else
          ! AGMG para
          !call AGMGpara(Aq,Bq1,Nc,Mband,Nnode,Eps,nprocs,myrank)
          !call AGMGpara(Aq,Bq2,Nc,Mband,Nnode,Eps,nprocs,myrank)
          !call AGMGpara(Aq,Bq3,Nc,Mband,Nnode,Eps,nprocs,myrank)
      endif
      !call cpu_time(time_end)
      !write(*,*) time_end-time_start,'sec'
      
      DO 460 I=1,NNODE
      Q1(I)=BQ1(I)
      Q2(I)=BQ2(I)
      Q3(I)=BQ3(I)
460   CONTINUE
      RETURN
      END

C***********************************************************************
C---- this subroutine generates nodal connections from element connectivity
C**********************************************************************

      SUBROUTINE CONECTFLOW(ICE,MB,NC,ND,NEL,NN,NODE,NODEL,NT)
      
      integer i,j,k,l,m,n,i1,i2
      integer MIN,N1,N2,nus,IE,IN
      
      integer nn,nel
      integer ICE(NN),NC(NN,MB),ND(NN),NODE(NEL,9),
     * NT(NN)
      real*8 PRE(NN)
	!integer,allocatable:: NODEL(:,:)
	!ALLOCATE(NODEL(NN,64))
	integer NODEL(NN,64)
      
      nc(:,:)=0
      
      DO 10 I=1,NN
      ICE(I)=0
      NT(I)=1
      NC(I,1)=I
      DO 10 J=1,64
 10   NODEL(I,J)=0
      DO 20 I=1,NEL
C---- determine if it is a triangular prism element or rectangular
      NUS=8
      !IF(NODE(I,7).EQ.0) NUS=6
	!IF(NODE(I,5).EQ.0) NUS=4 
      IF(NODE(I,7).EQ.NODE(I,6)) NUS=6
      IF(NODE(I,5).EQ.NODE(I,4)) NUS=4 
      DO 20 I1=1,NUS
      N1=NODE(I,I1)
      ICE(N1)=ICE(N1)+1
      NODEL(N1,ICE(N1))=I
      DO 30 I2=1,NUS
      IF(I1.EQ.I2) GO TO 30
      N2=NODE(I,I2)
      DO 40 J=1,NT(N1)
      IF(NC(N1,J).EQ.N2) GO TO 30
 40   CONTINUE
      NT(N1)=NT(N1)+1
      NC(N1,NT(N1))=N2
 30   CONTINUE
 20   CONTINUE
      DO 50 I=1,NN
      IF(NT(I).EQ.1) GO TO 50
      DO 60 J=1,NT(I)-1
      DO 60 K=J+1,NT(I)
      IF(NC(I,K).LT.NC(I,J)) THEN
        MIN=NC(I,K)
        NC(I,K)=NC(I,J)
        NC(I,J)=MIN
      ENDIF
 60   CONTINUE
 50   CONTINUE
      DO 70 I=1,NN
      DO 80 J=1,NT(I)
      IF(NC(I,J).EQ.I) THEN
        ND(I)=J
        GO TO 70
      ENDIF
 80   CONTINUE
 70   CONTINUE
      
      ! yuli deleted. 2020.04.22
!      DO 90 I=1,NN
!      PRE(I)=ICE(I)
!      DO 100 J=1,PRE(I)
!      IE=NODEL(I,J)
!      NUS=8
!      !IF(NODE(IE,7).EQ.0) NUS=6
!	!IF(NODE(IE,5).EQ.0) NUS=4  
!      IF(NODE(IE,7).EQ.NODE(IE,6)) NUS=6
!      IF(NODE(IE,5).EQ.NODE(IE,4)) NUS=4
!      DO 110 K=1,NUS
!      IN=NODE(IE,K)
!      DO 120 L=1,PRE(IN)
!      DO 130 M=1,ICE(I)
!      IF(NODEL(IN,L).EQ.NODEL(I,M)) GO TO 110
!130   CONTINUE
!      ICE(I)=ICE(I)+1
!      NODEL(I,ICE(I))=NODEL(IN,L)
!120   CONTINUE
!110   CONTINUE
!100   CONTINUE
! 90   CONTINUE
      RETURN
      END

!***********************************************************
	!calculate parameters for linear triangular prism element
	subroutine prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)

	implicit none
	!dummy vriables
	integer nnode
	real*8 x(nnode),y(nnode),z(nnode)
	Integer ng(6)
	real*8 bi(3),ci(3),area,w2
        CI(1)=X(NG(3))-X(NG(2))
        CI(2)=X(NG(1))-X(NG(3))
        CI(3)=X(NG(2))-X(NG(1))
        BI(1)=Y(NG(2))-Y(NG(3))
        BI(2)=Y(NG(3))-Y(NG(1))
        BI(3)=Y(NG(1))-Y(NG(2))
        W2=Z(NG(4))-Z(NG(1))
        AREA=.5*(CI(3)*BI(2)-CI(2)*BI(3))
	  
	return
	end
!*********************************************************************
!	calculate  tetrahedron element shape function parameters
	subroutine Tetraparameters(x,y,z,ng,a,b,c,d,vol,nnode)
	implicit none
	!dummy variables
	integer nnode
	integer ng(4)
	real*8 x(nnode),y(nnode),z(nnode)
	real*8 a(4),b(4),c(4),d(4)
	real*8 vol
        A(1)=X(NG(2))*(Y(NG(3))*Z(NG(4))-Y(NG(4))*Z(NG(3)))-
     *	   Y(NG(2))*(X(NG(3))*Z(NG(4))-X(NG(4))*Z(NG(3)))+
     *       Z(NG(2))*(X(NG(3))*Y(NG(4))-X(NG(4))*Y(NG(3)))

        A(2)=X(NG(4))*(Y(NG(3))*Z(NG(1))-Y(NG(1))*Z(NG(3)))-
     *	   Y(NG(4))*(X(NG(3))*Z(NG(1))-X(NG(1))*Z(NG(3)))+
     *       Z(NG(4))*(X(NG(3))*Y(NG(1))-X(NG(1))*Y(NG(3)))

        A(3)=X(NG(4))*(Y(NG(1))*Z(NG(2))-Y(NG(2))*Z(NG(1)))-
     *	   Y(NG(4))*(X(NG(1))*Z(NG(2))-X(NG(2))*Z(NG(1)))+
     *       Z(NG(4))*(X(NG(1))*Y(NG(2))-X(NG(2))*Y(NG(1)))

        A(4)=X(NG(1))*(Y(NG(3))*Z(NG(2))-Y(NG(2))*Z(NG(3)))-
     *	   Y(NG(1))*(X(NG(3))*Z(NG(2))-X(NG(2))*Z(NG(3)))+
     *       Z(NG(1))*(X(NG(3))*Y(NG(2))-X(NG(2))*Y(NG(3)))

	  B(1)=Y(NG(2))*(Z(NG(4))-Z(NG(3)))+
     *	   Y(NG(3))*(Z(NG(2))-Z(NG(4)))+
     *	   Y(NG(4))*(Z(NG(3))-Z(NG(2)))

	  B(2)=Y(NG(1))*(Z(NG(3))-Z(NG(4)))+
     *	   Y(NG(4))*(Z(NG(1))-Z(NG(3)))+
     *	   Y(NG(3))*(Z(NG(4))-Z(NG(1)))

	  B(3)=Y(NG(1))*(Z(NG(4))-Z(NG(2)))+
     *	   Y(NG(2))*(Z(NG(1))-Z(NG(4)))+
     *	   Y(NG(4))*(Z(NG(2))-Z(NG(1)))

	  B(4)=Y(NG(1))*(Z(NG(2))-Z(NG(3)))+
     *	   Y(NG(3))*(Z(NG(1))-Z(NG(2)))+
     *	   Y(NG(2))*(Z(NG(3))-Z(NG(1)))

	  C(1)=X(NG(2))*(Z(NG(3))-Z(NG(4)))+
     *       X(NG(3))*(Z(NG(4))-Z(NG(2)))+
     *       X(NG(4))*(Z(NG(2))-Z(NG(3)))

	  C(2)=X(NG(1))*(Z(NG(4))-Z(NG(3)))+
     *       X(NG(4))*(Z(NG(3))-Z(NG(1)))+
     *       X(NG(3))*(Z(NG(1))-Z(NG(4)))
	  
        C(3)=X(NG(1))*(Z(NG(2))-Z(NG(4)))+
     *       X(NG(2))*(Z(NG(4))-Z(NG(1)))+
     *       X(NG(4))*(Z(NG(1))-Z(NG(2)))

        C(4)=X(NG(1))*(Z(NG(3))-Z(NG(2)))+
     *       X(NG(3))*(Z(NG(2))-Z(NG(1)))+
     *       X(NG(2))*(Z(NG(1))-Z(NG(3)))
 
        D(1)=X(NG(2))*(Y(NG(4))-Y(NG(3)))+
     *       X(NG(3))*(Y(NG(2))-Y(NG(4)))+
     *       X(NG(4))*(Y(NG(3))-Y(NG(2)))

	  D(2)=X(NG(1))*(Y(NG(3))-Y(NG(4)))+
     *       X(NG(4))*(Y(NG(1))-Y(NG(3)))+
     *       X(NG(3))*(Y(NG(4))-Y(NG(1)))

	  D(3)=X(NG(1))*(Y(NG(4))-Y(NG(2)))+
     *       X(NG(2))*(Y(NG(1))-Y(NG(4)))+
     *       X(NG(4))*(Y(NG(2))-Y(NG(1)))

        D(4)=X(NG(1))*(Y(NG(2))-Y(NG(3)))+
     *       X(NG(3))*(Y(NG(1))-Y(NG(2)))+
     *       X(NG(2))*(Y(NG(3))-Y(NG(1)))
	  call TetraVol(x,y,z,ng,vol,nnode)

	return
	end

!*********************************************************************
!	calculate  tetrahedron element volume
	subroutine TetraVol(x,y,z,ng,vol,nnode)
	implicit none
	!dummy variables
	integer nnode
	integer ng(4)
	real*8 x(nnode),y(nnode),z(nnode)
	real*8 vol
 
	  VOL=((X(NG(2))-X(NG(1)))*(Y(NG(3))*Z(NG(4))-Y(NG(4))*Z(NG(3)))-
     *    (Y(NG(2))-Y(NG(1)))*(X(NG(3))*Z(NG(4))-X(NG(4))*Z(NG(3)))+
     *    (Z(NG(2))-Z(NG(1)))*(X(NG(3))*Y(NG(4))-X(NG(4))*Y(NG(3)))+
     *    (X(NG(4))-X(NG(3)))*(Y(NG(1))*Z(NG(2))-Y(NG(2))*Z(NG(1)))-
     *    (Y(NG(4))-Y(NG(3)))*(X(NG(1))*Z(NG(2))-X(NG(2))*Z(NG(1)))+
     *    (Z(NG(4))-Z(NG(3)))*(X(NG(1))*Y(NG(2))-X(NG(2))*Y(NG(1))))/6.
	return
	end

C***********************************************************************
C-- this subroutine computes and writes the moisture profile
C***********************************************************************
 
      SUBROUTINE MOIST_3D(Ne,Nn,Nodmat,P,T,T1)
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
 
      DIMENSION Nodmat(Ne,9) , P(Nn) , T(Ne) , T1(Nn)
	
      DO n = 1 , Ne
        ! Yu-Li 2016.01.11 Separate material and computational grid start.
        !m = nodmat(n,9)
        m = n
        ! Yu-Li 2016.01.11 Separate material and computational grid end.
        !nus = 8                                                      !JSC put this into the do circle
        !IF ( Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) nus = 3     !JSC put this into the do circle
        nus=8
        IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
        IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
        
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
      END SUBROUTINE
      