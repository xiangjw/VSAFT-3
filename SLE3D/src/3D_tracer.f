C**********************************************************************
C---- Subroutine for moving the particles back along the characteristics
C**********************************************************************

      SUBROUTINE MOVE_3D(CP,C1,DT,KD,NE,NN,ND,NOD,Q1,Q2,Q3,T,
     & X,Y,Z,KN)
	use material
      implicit none
      
      integer NOD(NN,64),KD(NN),NE,NN,ND(NE,9)
      real*8 CP(NN),C1(NN),Q1(NN),Q2(NN),
     *  Q3(NN),SF(8),T(NN),X(NN),Y(NN),Z(NN)
	real*8 NAPLNode(NN),KN,dt
      real*8 v1,v2,v3,x1,x2,x3,x4,y1,y2,y3,y4,z1,z2,z3,z4,
     & dx1,dx2,dx3,dx4,dy1,dy2,dy3,dy4,dz1,dz2,dz3,dz4
      
      integer i,j,k,m,n,nep
      integer NK
      integer nus
      real*8 RI

!	Calculate DNAPL residual saturation at nodes (approximate) Junfeng 2005
      DO I=1,NE
          NUS=8
          IF(ND(I,7).EQ.ND(I,6)) NUS=6
          IF(ND(I,5).EQ.ND(I,4)) NUS=4
          
          M=ND(I,9)
          DO J=1,NUS
              N=ND(I,J)
              NAPLNode(N)=SatDNAPL(M)
          enddo		
	enddo
		
      RI=1./(1.+AK3)
      DO 10 I=1,NN
      IF(KD(I).EQ.1) THEN
        CP(I)=C1(I)
        GO TO 10
      ENDIF
!	RI includes DNAPL effects,Junfeng 2005
	RI=1/(1. +KN*NAPLNode(I)/T(I)+AK3)
!	RI = 1/(1. + AK3)

      V1=Q1(I)/T(I)*RI
      V2=Q2(I)/T(I)*RI
      V3=Q3(I)/T(I)*RI
      X1=X(I)-.5*V1*DT
      Y1=Y(I)-.5*V2*DT
      Z1=Z(I)-.5*V3*DT
      CALL SHAPE_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X1,Y1,Z1,X,Y,Z)
      DX1=2.*(X(I)-X1)
      DY1=2.*(Y(I)-Y1)
      DZ1=2.*(Z(I)-Z1)
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 20 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 20   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      X2=X(I)-.5*V1*DT
      Y2=Y(I)-.5*V2*DT
      Z2=Z(I)-.5*V3*DT
      CALL SHAPE_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X2,Y2,Z2,X,Y,Z)
      DX2=2.*(X(I)-X2)
      DY2=2.*(Y(I)-Y2)
      DZ2=2.*(Z(I)-Z2)
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 30 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 30   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      X3=X(I)-V1*DT
      Y3=Y(I)-V2*DT
      Z3=Z(I)-V3*DT
      CALL SHAPE_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X3,Y3,Z3,X,Y,Z)
      DX3=X(I)-X3
      DY3=Y(I)-Y3
      DZ3=Z(I)-Z3
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 40 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 40   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      DX4=V1*DT
      DY4=V2*DT
      DZ4=V3*DT
      X4=X(I)-(DX1+2.*DX2+2.*DX3+DX4)/6.
      Y4=Y(I)-(DY1+2.*DY2+2.*DY3+DY4)/6.
      Z4=Z(I)-(DZ1+2.*DZ2+2.*DZ3+DZ4)/6.
      CALL SHAPE_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X4,Y4,Z4,X,Y,Z)
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      CP(I)=0.
      DO 50 K=1,NUS
 50   CP(I)=CP(I)+SF(K)*C1(ND(NEP,K))
 10   CONTINUE
      RETURN
      END
C**********************************************************************
C---- Subroutine for moving the particles back along the characteristics
C**********************************************************************

      SUBROUTINE MOVE2_3D(CP,C1,DT,KD,NE,NN,ND,Locate,NOD,Q1,Q2,Q3,T,
     & X,Y,Z,KN,nx,ny,nz,CompElemCenter2,CompElemCenterValue)
	use material
      implicit none
      
      integer NOD(NN,64),KD(NN),NE,NN,ND(NE,9),Locate(NN)
      real*8 CP(NN),C1(NN),Q1(NN),Q2(NN),
     *  Q3(NN),SF(8),T(NN),X(NN),Y(NN),Z(NN)
	real*8 NAPLNode(NN),KN,dt
      real*8 v1,v2,v3,x1,x2,x3,x4,y1,y2,y3,y4,z1,z2,z3,z4,
     & dx1,dx2,dx3,dx4,dy1,dy2,dy3,dy4,dz1,dz2,dz3,dz4
      
      integer i,j,k,m,n,nep
      integer NK
      integer nus
      real*8 RI
      
      ! Store MatCenter into a 2-D or 3-D array.
      integer nx,ny,nz ! Number of element in xyz directions
      real*8 CompElemCenter2(nx,ny,nz),CompElemCenterValue(NE,3) ! Link MatCenter to element number
      real*8 maxx,minx,maxy,miny,maxz,minz

      ! Yu-Li modified. 2020.04.22
      
      minx=minval(x(:))
      maxx=maxval(x(:))
      miny=minval(y(:))
      maxy=maxval(y(:))
      minz=minval(z(:))
      maxz=maxval(z(:))
      
!	Calculate DNAPL residual saturation at nodes (approximate) Junfeng 2005
      DO I=1,NE
          NUS=8
          IF(ND(I,7).EQ.ND(I,6)) NUS=6
          IF(ND(I,5).EQ.ND(I,4)) NUS=4
          
          M=ND(I,9)
          DO J=1,NUS
              N=ND(I,J)
              NAPLNode(N)=SatDNAPL(M)
          enddo		
	enddo
		
      !RI=1./(1.+AK3)
      DO 10 I=1,NN
      IF(KD(I).EQ.1) THEN
        CP(I)=C1(I)
        GO TO 10
      ENDIF
!	RI includes DNAPL effects,Junfeng 2005
	RI=1/(1. +KN*NAPLNode(I)/T(I)+AK3)
!	RI = 1/(1. + AK3)

      ! eq see: A Numerical Model for Water Flow and Chemical Transport in Variably Saturated Porous Media
      ! Fourth-order Runge-Kutta
      ! Assume time is fixed on the previous time step.
      V1=Q1(I)/T(I)*RI          ! eq. 17
      V2=Q2(I)/T(I)*RI
      V3=Q3(I)/T(I)*RI
      X1=X(I)-.5*V1*DT
      Y1=Y(I)-.5*V2*DT
      Z1=Z(I)-.5*V3*DT
      !call find_elem_3D(x1,y1,z1,x,y,z,NN,NE,ND,NOD,locate,v2,v3,I,NEP)
      call find_elem2_3D(x1,y1,z1,x,y,z,NN,NE,ND,NEP,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny,maxz,minz)
      CALL SHAPE2_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X1,Y1,Z1,X,Y,Z)
      DX1=2.*(X(I)-X1)
      DY1=2.*(Y(I)-Y1)
      DZ1=2.*(Z(I)-Z1)
      
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 20 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 20   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      X2=X(I)-.5*V1*DT
      Y2=Y(I)-.5*V2*DT
      Z2=Z(I)-.5*V3*DT
      !call find_elem_3D(x2,y2,z2,x,y,z,NN,NE,ND,NOD,locate,v2,v3,I,NEP)
      call find_elem2_3D(x2,y2,z2,x,y,z,NN,NE,ND,NEP,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny,maxz,minz)
      CALL SHAPE2_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X2,Y2,Z2,X,Y,Z)
      DX2=2.*(X(I)-X2)
      DY2=2.*(Y(I)-Y2)
      DZ2=2.*(Z(I)-Z2)
      
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 30 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 30   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      X3=X(I)-V1*DT
      Y3=Y(I)-V2*DT
      Z3=Z(I)-V3*DT
      !call find_elem_3D(x3,y3,z3,x,y,z,NN,NE,ND,NOD,locate,v2,v3,I,NEP)
      call find_elem2_3D(x3,y3,z3,x,y,z,NN,NE,ND,NEP,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny,maxz,minz)
      CALL SHAPE2_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X3,Y3,Z3,X,Y,Z)
      DX3=X(I)-X3
      DY3=Y(I)-Y3
      DZ3=Z(I)-Z3
      
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      V1=0.
      V2=0.
      V3=0.
      DO 40 K=1,NUS
      NK=ND(NEP,K)
      V1=V1+SF(K)*Q1(NK)/T(NK)*RI
      V2=V2+SF(K)*Q2(NK)/T(NK)*RI
 40   V3=V3+SF(K)*Q3(NK)/T(NK)*RI
      DX4=V1*DT
      DY4=V2*DT
      DZ4=V3*DT
      
      X4=X(I)-(DX1+2.*DX2+2.*DX3+DX4)/6.   ! eq. 18e
      Y4=Y(I)-(DY1+2.*DY2+2.*DY3+DY4)/6.
      Z4=Z(I)-(DZ1+2.*DZ2+2.*DZ3+DZ4)/6.
      
      !call find_elem_3D(x4,y4,z4,x,y,z,NN,NE,ND,NOD,locate,v2,v3,I,NEP)
      call find_elem2_3D(x4,y4,z4,x,y,z,NN,NE,ND,NEP,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny,maxz,minz)
      CALL SHAPE2_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X4,Y4,Z4,X,Y,Z)
      NUS=8
      IF(ND(NEP,7).EQ.ND(NEP,6)) NUS=6
      IF(ND(NEP,5).EQ.ND(NEP,4)) NUS=4
      CP(I)=0.
      DO 50 K=1,NUS
 50   CP(I)=CP(I)+SF(K)*C1(ND(NEP,K))
 10   CONTINUE
      
      RETURN
      END

C**********************************************************************
C-- This subroutine computes the concentration by solving the transport
C-- equation (dispersive part only).  
C**********************************************************************
      SUBROUTINE CONCNT_3D(AC,BC,BAL,C,CP,CPULSE,CS,C1,
     * DT,EPS,KODEC,LOC,MBAND,NCO,NDI,NELEM,NNODE,NODMAT,
     * NT,Q1,Q2,Q3,SFLX,TE,TN,X,XI,Y,Z,KN,
     * AdjFlag,lochdata,LA,samptime,LocType,
     & ForParaFlag,nprocs,myrank)
 	use material
	implicit none
      include 'mpif.h'
      
      ! MPI
      integer nprocs,myrank,ierr
      integer istart,iend
      
	!dummy variables
	real*8 BAL,CPULSE,DT,EPS,KN,XI
	integer MBAND,NELEM,NNODE
	real*8 C(NNODE),CP(NNODE),CS(NNODE),C1(NNODE)
	integer KODEC(NNODE),LOC(NNODE),NCO(NNODE,MBAND)
	integer NDI(NNODE),NT(NNODE),NODMAT(NELEM,9)
	real*8 Q1(NNODE),Q2(NNODE),Q3(NNODE),SFLX(NNODE)
	real*8 TE(NELEM),TN(NNODE),X(NNODE),Y(NNODE),Z(NNODE)
	integer AdjFlag,lochdata,LA,SampTime,LocType
	

	!local variables
	real*8 AC(nnode,mband),BC(nnode)
	integer I,J,N,M,NUS,K,NJ
	real*8 AXX(8,8),AXY(8,8),AXZ(8,8),AYY(8,8),AYZ(8,8)
      real*8 AZZ(8,8),BI(3),CI(3),ER(8),EL(8,8),F1(8)
	integer NG(8)
	real*8 FAC4,FAC2,FAC3,FAC1,FLUX,Q1AV,Q2AV,Q3AV,THAV
	real*8 V,SQRT,DXX,DXY,DXZ,DYY,DYZ,DZZ
	real*8 DNAPL,W2,AREA,CONS,W1,W3
	real*8 C11,C12,C13,C22,C23,C33,C2,C4
	integer IFACE,NA,NB,NC,ND,N1,N2,N3,N4,IN
	real*8 AR,CB,SUM
	Integer Itmethod,node
      
      ! Forward solver parallel
      integer ForParaFlag


	AC(:,:)=0
      BC(:)=0
	itmethod=1 ! Picard

      DO 10 I=1,NNODE
      BC(I)=0.
      DO 10 J=1,MBAND
 10   AC(I,J)=0.
C---- compute the constant factors to be used later 
      FAC4=1./(1.+0.5*AK2*DT)
      FAC2=(1.+AK3)/DT
      FAC3=FAC4*(AK1+VLAMDA+0.5*VLAMDA*AK2*DT)
      FAC1=XI*FAC3+FAC2
      FAC4=FAC4*AK2
      DO 20 N=1,NELEM
      M=NODMAT(N,9)
C---- determine if this is a triangular or rectangular prism element
      NUS=8
      IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
      IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
C---- initialize  ER(I) array -- element right hand vector
C----           EL(I,J) array -- element left hand matrix.
      FLUX=0.
      Q1AV=0.
      Q2AV=0.
      Q3AV=0.
      THAV=TE(N)
      DO 30 I=1,NUS
C---- NG is the global node number
      NG(I)=NODMAT(N,I)
      FLUX=FLUX+ABS(SFLX(NG(I)))
      Q1AV=Q1AV+Q1(NG(I))/NUS
      Q2AV=Q2AV+Q2(NG(I))/NUS
      Q3AV=Q3AV+Q3(NG(I))/NUS
      ER(I)=0.
      F1(I)=0.
      DO 30 J=1,NUS
 30   EL(I,J)=0.
C---- Compute the centroidal values of disperion coefficients 
      V=SQRT(Q1AV*Q1AV+Q2AV*Q2AV+Q3AV*Q3AV)
      DXX=(DLONG(M)-DTR(M))*Q1AV*Q1AV/V+DTR(M)*V+DMOL(M)
      DXY=(DLONG(M)-DTR(M))*Q1AV*Q2AV/V
      DXZ=(DLONG(M)-DTR(M))*Q1AV*Q3AV/V 
      DYY=(DLONG(M)-DTR(M))*Q2AV*Q2AV/V+DTR(M)*V+DMOL(M)
      DYZ=(DLONG(M)-DTR(M))*Q2AV*Q3AV/V
      DZZ=(DLONG(M)-DTR(M))*Q3AV*Q3AV/V+DTR(M)*V+DMOL(M)
!----Compute DNAPL residual factor by Junfeng 2005
	DNAPL=KN*SatDNAPL(M)
C---- compute element matrices for triangular element (No upstream weighting)
      IF(NUS.EQ.6) THEN
	  call prism_parameter(x,y,z,ng,bi,ci,area,w2,nnode)
C----   compute the elements of the coefficient matrix,Aij
        CONS=W2/AREA/24.
        C11=DXX*CONS
        C12=DXY/6.
        C13=DXZ*CONS
        C22=DYY*AREA/W2/12.
        C23=DYZ/6.
        C33=DZZ*CONS
        C2=2.*C11
        DO 40 I=1,3
        DO 40 J=I,3
        AXX(I,J)=C2*BI(I)*BI(J)
 40     AXX(I+3,J+3)=AXX(I,J)
        DO 50 I=1,3
        DO 50 J=1,3
 50     AXX(I,J+3)=C11*BI(I)*BI(J)
        DO 60 I=1,3
        DO 60 J=I,3
        AXY(I,J)=-C12*(BI(I)+BI(J))
 60     AXY(I+3,J+3)=-AXY(I,J)
        DO 70 I=1,3
        DO 70 J=1,3
 70     AXY(I,J+3)=C12*(BI(I)-BI(J))
        C2=2.*C13
        DO 80 I=1,3
        DO 80 J=I,3
        AXZ(I,J)=C2*(BI(I)*CI(J)+BI(J)*CI(I))
 80     AXZ(I+3,J+3)=AXZ(I,J)
        DO 90 I=1,3
        DO 90 J=1,3
 90     AXZ(I,J+3)=C13*(BI(I)*CI(J)+BI(J)*CI(I))
        C2=2.*C22
        DO 100 I=1,3
        DO 100 J=I,3
        AYY(I,J)=C22
        IF(I.EQ.J) AYY(I,J)=C2
 100    AYY(I+3,J+3)=AYY(I,J)
        DO 110 I=1,3
        DO 110 J=1,3
        AYY(I,J+3)=-C22
 110    IF(I.EQ.J) AYY(I,J+3)=-C2
        DO 120 I=1,3
        DO 120 J=I,3
        AYZ(I,J)=-C23*(CI(I)+CI(J))
 120    AYZ(I+3,J+3)=-AYZ(I,J)
        DO 130 I=1,3
        DO 130 J=1,3
 130    AYZ(I,J+3)=C23*(CI(I)-CI(J))
        C2=2.*C33
        DO 140 I=1,3
        DO 140 J=I,3
        AZZ(I,J)=C2*CI(I)*CI(J)
 140    AZZ(I+3,J+3)=AZZ(I,J)
        DO 150 I=1,3
        DO 150 J=1,3
 150    AZZ(I,J+3)=C33*CI(I)*CI(J)
        DO 160 I=1,6
        DO 160 J=I,6
 160    EL(I,J)=AXX(I,J)+AXY(I,J)+AXZ(I,J)+AYY(I,J)+AYZ(I,J)+AZZ(I,J)
        DO 170 I=2,6
        DO 170 J=1,I-1
 170    EL(I,J)=EL(J,I)
C----   formulate the Bij matrix and multiply with conc/DT to get B vector
C       also add the B matrix to the A matrix after multiplying by LAMBDA
C---    and also after dividing by DT (for transient case). Add the flux also.
        IF(FLUX.EQ.0) GO TO 8
        DO 180 IFACE=1,5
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
        IF(SFLX(N1)*SFLX(N2)*SFLX(N3).EQ.0.0) GO TO 180
        AR=AREA/12.
        F1(NA)=F1(NA)+AR*(2.*SFLX(N1)+SFLX(N2)+SFLX(N3))
        F1(NB)=F1(NB)+AR*(SFLX(N1)+2.*SFLX(N2)+SFLX(N3))
        F1(NC)=F1(NC)+AR*(SFLX(N1)+SFLX(N2)+2.*SFLX(N3))
        GO TO 180
  7     N1=NG(NA)
        N2=NG(NB)
        N3=NG(NC)
        N4=NG(ND)
        IF(SFLX(N1)*SFLX(N2)*SFLX(N3)*SFLX(N4).EQ.0.0) GO TO 180
        AR=W2*SQRT((X(N1)-X(N4))*(X(N1)-X(N4))+(Z(N1)-Z(N4))*
     *     (Z(N1)-Z(N4)))/36.
        F1(NA)=F1(NA)+AR*(4.*SFLX(N1)+2.*SFLX(N2)+SFLX(N3)+2.*SFLX(N4))
        F1(NB)=F1(NB)+AR*(2.*SFLX(N1)+4.*SFLX(N2)+2.*SFLX(N3)+SFLX(N4))
        F1(NC)=F1(NC)+AR*(SFLX(N1)+2.*SFLX(N2)+4.*SFLX(N3)+2.*SFLX(N4))
        F1(ND)=F1(ND)+AR*(2.*SFLX(N1)+SFLX(N2)+2.*SFLX(N3)+4.*SFLX(N4))
 180    CONTINUE
  8     CB=AREA*W2/72.
        C2=2.*CB
        DO 190 I=1,3
        DO 190 J=1,3
        AXX(I,J+3)=CB
        IF(I.EQ.J) AXX(I,J+3)=C2
        AXX(I,J)=2.*AXX(I,J+3)
        AXX(I+3,J)=AXX(I,J+3)
 190    AXX(I+3,J+3)=AXX(I,J)
      ELSE
C----   compute element matrices for rectangular element 
        W1=X(NG(2))-X(NG(1))
        W2=Y(NG(5))-Y(NG(1))
        W3=Z(NG(4))-Z(NG(1))
C----   formulate the coefficient matrix A at the element level
        C11=DXX*W2*W3/W1/36.
        C12=DXY*W3/12.
        C13=DXZ*W2/12.
        C22=DYY*W3*W1/W2/36.
        C23=DYZ*W1/12.
        C33=DZZ*W1*W2/W3/36.
        C2=2.*C11
        C4=4.*C11
        AXX(1,5)=C2
        AXX(1,6)=-C2
        AXX(1,7)=-C11
        AXX(1,8)=C11
        AXX(2,5)=-C2
        AXX(2,6)=C2
        AXX(2,7)=C11
        AXX(2,8)=-C11
        AXX(3,5)=-C11
        AXX(3,6)=C11
        AXX(3,7)=C2
        AXX(3,8)=-C2
        AXX(4,5)=C11
        AXX(4,6)=-C11
        AXX(4,7)=-C2
        AXX(4,8)=C2
        DO 200 I=1,4
        DO 200 J=1,4
        AXX(I,J)=2.*AXX(I,J+4)
        AXX(I+4,J)=AXX(I,J+4)
 200    AXX(I+4,J+4)=AXX(I,J)
        AXY(1,1)=2.
        AXY(1,2)=0.
        AXY(1,3)=0.
        AXY(1,4)=1.
        AXY(1,5)=0.
        AXY(1,6)=-2.
        AXY(1,7)=-1.
        AXY(1,8)=0.
        AXY(2,1)=0.
        AXY(2,2)=-2.
        AXY(2,3)=-1.
        AXY(2,4)=0.
        AXY(2,5)=2.
        AXY(2,6)=0.
        AXY(2,7)=0.
        AXY(2,8)=1.
        DO 210 I=1,8
        AXY(5,I)=-AXY(2,I)
 210    AXY(6,I)=-AXY(1,I)
        DO 220 I=1,4
        AXY(3,I)=AXY(2,5-I)
        AXY(3,I+4)=AXY(2,9-I)
        AXY(4,I)=AXY(1,5-I)
        AXY(4,I+4)=AXY(1,9-I)
        AXY(7,I)=AXY(6,5-I)
        AXY(7,I+4)=AXY(6,9-I)
        AXY(8,I)=AXY(5,5-I)
 220    AXY(8,I+4)=AXY(5,9-I)
        AXZ(1,1)=2.
        AXZ(1,2)=0.
        AXZ(1,3)=-2.
        AXZ(1,4)=0.
        AXZ(1,5)=1.
        AXZ(1,6)=0.
        AXZ(1,7)=-1.
        AXZ(1,8)=0.
        AXZ(2,1)=0.
        AXZ(2,2)=-2.
        AXZ(2,3)=0.
        AXZ(2,4)=2.
        AXZ(2,5)=0.
        AXZ(2,6)=-1.
        AXZ(2,7)=0.
        AXZ(2,8)=1.
        DO 230 I=1,8
        AXZ(3,I)=-AXZ(1,I)
 230    AXZ(4,I)=-AXZ(2,I)
        DO 240 I=1,4
        DO 240 J=1,4
        AXZ(I+4,J)=AXZ(I,J+4)
 240    AXZ(I+4,J+4)=AXZ(I,J)
        C2=2.*C22
        C4=4.*C22
        AYY(1,5)=-C4
        AYY(1,6)=-C2
        AYY(1,7)=-C22
        AYY(1,8)=-C2
        AYY(2,5)=-C2
        AYY(2,6)=-C4
        AYY(2,7)=-C2
        AYY(2,8)=-C22
        AYY(3,5)=-C22
        AYY(3,6)=-C2
        AYY(3,7)=-C4
        AYY(3,8)=-C2
        AYY(4,5)=-C2
        AYY(4,6)=-C22
        AYY(4,7)=-C2
        AYY(4,8)=-C4
        DO 250 I=1,4
        DO 250 J=1,4
        AYY(I,J)=-AYY(I,J+4)
        AYY(I+4,J)=AYY(I,J+4)
 250    AYY(I+4,J+4)=AYY(I,J)
        AYZ(1,1)=2.
        AYZ(1,2)=1.
        AYZ(1,3)=0.
        AYZ(1,4)=0.
        AYZ(1,5)=0.
        AYZ(1,6)=0.
        AYZ(1,7)=-1.
        AYZ(1,8)=-2.
        AYZ(3,1)=0.
        AYZ(3,2)=0.
        AYZ(3,3)=-2.
        AYZ(3,4)=-1.
        AYZ(3,5)=1.
        AYZ(3,6)=2.
        AYZ(3,7)=0.
        AYZ(3,8)=0.
        DO 260 I=1,7,2
        AYZ(2,I)=AYZ(1,I+1)
        AYZ(2,I+1)=AYZ(1,I)
        AYZ(4,I)=AYZ(3,I+1)
 260    AYZ(4,I+1)=AYZ(3,I)
        DO 270 I=1,8
        AYZ(5,I)=-AYZ(4,I)
        AYZ(6,I)=-AYZ(3,I)
        AYZ(7,I)=-AYZ(2,I)
 270    AYZ(8,I)=-AYZ(1,I)
        C2=2.*C33
        C4=4.*C33
        AZZ(1,5)=C2
        AZZ(1,6)=C33
        AZZ(1,7)=-C33
        AZZ(1,8)=-C2
        AZZ(2,5)=C33
        AZZ(2,6)=C2
        AZZ(2,7)=-C2
        AZZ(2,8)=-C33
        AZZ(3,5)=-C33
        AZZ(3,6)=-C2
        AZZ(3,7)=C2
        AZZ(3,8)=C33
        AZZ(4,5)=-C2
        AZZ(4,6)=-C33
        AZZ(4,7)=C33
        AZZ(4,8)=C2
        DO 280 I=1,4
        DO 280 J=1,4
        AZZ(I,J)=2.*AZZ(I,J+4)
        AZZ(I+4,J)=AZZ(I,J+4)
 280    AZZ(I+4,J+4)=AZZ(I,J)
        DO 290 I=1,8
        DO 290 J=1,8
 290    EL(I,J)=AXX(I,J)+C12*AXY(I,J)+C13*AXZ(I,J)+AYY(I,J)+C23*AYZ(I,J)
     *         +AZZ(I,J)
C----   formulate the Bij matrix and multiply with conc/DT to get B vector
C       also add the B matrix to the A matrix after multiplying by LAMBDA
C---    and also after dividing by DT (for transient case). Add the flux also.
        IF(FLUX.EQ.0) GO TO 18
        DO 300 IFACE=1,6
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
        IF(SFLX(N1)*SFLX(N2)*SFLX(N3)*SFLX(N4).EQ.0.0) GO TO 300
        F1(NA)=F1(NA)+AR*(4.*SFLX(N1)+2.*SFLX(N2)+SFLX(N3)+2.*SFLX(N4))
        F1(NB)=F1(NB)+AR*(2.*SFLX(N1)+4.*SFLX(N2)+2.*SFLX(N3)+SFLX(N4))
        F1(NC)=F1(NC)+AR*(SFLX(N1)+2.*SFLX(N2)+4.*SFLX(N3)+2.*SFLX(N4))
        F1(ND)=F1(ND)+AR*(2.*SFLX(N1)+SFLX(N2)+2.*SFLX(N3)+4.*SFLX(N4))
  300   CONTINUE
 18     CB=W1*W2*W3/216.
        C2=2.*CB
        C4=4.*CB
        DO 310 I=1,4
        DO 310 J=1,4
        AXX(I,J+4)=C2
        IF(I.EQ.J) AXX(I,J+4)=C4
        IF(ABS(I-J).EQ.2) AXX(I,J+4)=CB
        AXX(I,J)=2.*AXX(I,J+4)
        AXX(I+4,J)=AXX(I,J+4)
 310    AXX(I+4,J+4)=AXX(I,J)
      ENDIF
      IF(XI.EQ.0.) THEN
        DO 320 I=1,NUS
        DO 320 J=1,NUS
        IF(I.EQ.J) GO TO 320
        AXX(I,I)=AXX(I,I)+AXX(I,J)
        AXX(I,J)=0.
 320    CONTINUE
      ENDIF

!---Now FAC2  and FAC! include DNAPL effects Junfeng 2005
	FAC2=(1.+DNAPL/THAV+AK3)/DT
!	FAC2=(1. + AK3)/DT
	FAC1=XI*FAC3+FAC2

      DO 330 I=1,NUS
      ER(I)=F1(I)
      DO 340 J=1,NUS
      ER(I)=ER(I)+FAC2*THAV*AXX(I,J)*CP(NG(J))-(1.-XI)*(EL(I,J)
     *           +FAC3*THAV*AXX(I,J))*C1(NG(J))
     *           +FAC4*BULKD(M)*AXX(I,J)*CS(NG(J))

340      EL(I,J)=XI*EL(I,J)+FAC1*THAV*AXX(I,J)



 330  CONTINUE
      DO 350 I=1,NUS
      IN=NG(I)
      DO 360 J=1,NUS
      DO 370 K=1,NT(IN)
      IF(NCO(IN,K).EQ.NG(J)) THEN
        AC(IN,K)=AC(IN,K)+EL(I,J)
        GO TO 360
      ENDIF
370   CONTINUE
360   CONTINUE
350   BC(IN)=BC(IN)+ER(I)
 20   CONTINUE

	!add source term here for adjoint equation
	if (AdjFlag == 1) then
		if (LA == samptime) then
			if (LocType == 0) then !on element
				do k=1,nus
					node=nodmat(lochdata,k)
					BC(node)=BC(node)-1./nus/dt
				enddo !k=1,nus
			endif

			if (LocType == 1) then !on node
				node=lochdata
				BC(node)=BC(node)-1./dt
			endif

		endif
	endif

      IF(XI.EQ.0) THEN
        DO 410 I=1,NNODE
410     CP(I)=BC(I)
        DO 420 I=1,NNODE
        BC(I)=BC(I)/AC(I,NDI(I))
        IF(KODEC(I).EQ.1) BC(I)=C1(I)
420     CONTINUE
      ELSE
        !CALL SPCIFY(AC,BC,KODEC,MBAND,NDI,NNODE,NT,C1,ITmethod)
        CALL SPECIFY(Ac,Bc,ITmethod,Kodec,Mband,NDI,Nnode,Nt,C1)
        DO 430 I=1,NNODE
430     CP(I)=BC(I)
          if(ForParaFlag==0) then
!        CALL ILUCG(AC,DEC,BC,EPS,LOC,MBAND,NCO,NDI,NNODE,NT,PVC,QVC,
!     *             RVC,SVC,XVC,C1)
!		    CALL ILUCG90(AC,BC,EPS,LOC,MBAND,NCO,NDI,NNODE,NT,C1)
             CALL ILUCG901(AC,BC,EPS,LOC,MBAND,NCO,NDI,NNODE,NT,C1)
              ! AGMG
              !call AGMG(Ac,Bc,NCO,Mband,Nnode,Eps,C1)
          else
              ! AGMG para
              !call AGMGpara(Ac,Bc,NCO,Mband,Nnode,Eps,nprocs,myrank)
          endif
      ENDIF
      DO 440 I=1,NNODE
      C(I)=BC(I)
440   BC(I)=CS(I)
      FAC4=1./(1.+0.5*AK2*DT)
      FAC1=FAC4*((1.-XI)*AK1*DT)
      FAC2=FAC4*XI*AK1*DT
      FAC3=FAC4*(1.-0.5*AK2*DT)
      DO 450 N=1,NELEM
      M=NODMAT(N,9)
      NUS=8
      IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
      IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
      DO 450 J=1,NUS
      I=NODMAT(N,J)
      CS(I)=TN(I)*(FAC1*C1(I)+FAC2*C(I))/BULKD(M)+FAC3*BC(I)
450   CONTINUE
      DO 460 I=1,NNODE
460   C1(I)=C(I)
      BAL=0.
      DO 470 I=1,NNODE
      SUM=0.
      DO 480 J=1,NT(I)
      NJ=NCO(I,J)
480   SUM=SUM+AC(I,J)*C(NJ)
      IF(KODEC(I).EQ.0) BAL=BAL+SUM-CP(I)
470   CONTINUE
      RETURN
      END

      SUBROUTINE SHAPE_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X1,Y1,Z1,X,Y,Z)
      integer KD(NN),ND(NE,9),NOD(NN,64),NN,NE,I,NEP
      real*8 SF(8),X(NN),Y(NN),Z(NN),X1,Y1,Z1

      X1OLD=X1
      Y1OLD=Y1
      Z1OLD=Z1
      DX=ABS(X(I)-X1)
      DY=ABS(Y(I)-Y1)
      DZ=ABS(Z(I)-Z1)
      MIN=1
      MAX=3
      IF(DY.LT.DX.OR.DZ.LT.DX) THEN
        IF(DY.LE.DZ) MIN=2
        IF(DY.GT.DZ) MIN=3
      ENDIF
      IF(DX.GT.DZ.OR.DY.GT.DZ) THEN
        IF(DX.GE.DY) MAX=1
        IF(DX.LT.DY) MAX=2
      ENDIF
      IF((MIN.EQ.1.AND.MAX.EQ.2).OR.(MIN.EQ.2.AND.MAX.EQ.1)) MID=3
      IF((MIN.EQ.2.AND.MAX.EQ.3).OR.(MIN.EQ.3.AND.MAX.EQ.2)) MID=1
      IF((MIN.EQ.3.AND.MAX.EQ.1).OR.(MIN.EQ.1.AND.MAX.EQ.3)) MID=2
      NTRY=1
1     DO 10 JJ=1,64
      J=NOD(I,JJ)
      IF(J.EQ.0) GO TO 2
      NEP=J
      N1=ND(J,1)
      IF(ND(J,7).EQ.0) THEN
        C1=X(ND(J,3))-X(ND(J,2))
        C2=X(N1)-X(ND(J,3))
        C3=X(ND(J,2))-X(N1)
        B1=Z(ND(J,2))-Z(ND(J,3))
        B2=Z(ND(J,3))-Z(N1)
        B3=Z(N1)-Z(ND(J,2))
        W2=Y(ND(J,4))-Y(N1)
        AR=1./(C3*B2-C2*B3)
        XR=AR*(X1-X(N1))
        YR=(Y1-Y(N1))/W2
        ZR=AR*(Z1-Z(N1))
        SF(1)=(1.+B1*XR+C1*ZR)*(1.-YR)
        SF(2)=(B2*XR+C2*ZR)*(1.-YR)
        SF(3)=(B3*XR+C3*ZR)*(1.-YR)
        SF(4)=(1.+B1*XR+C1*ZR)*YR
        SF(5)=(B2*XR+C2*ZR)*YR
        SF(6)=(B3*XR+C3*ZR)*YR
        IF(SF(1).GE.0.AND.SF(2).GE.0.AND.SF(3).GE.0.AND.SF(4).GE.0.
     *     .AND.SF(5).GE.0.AND.SF(6).GE.0) RETURN
      ELSE
        W1=X(ND(J,2))-X(N1)
        W2=Y(ND(J,5))-Y(N1)
        W3=Z(ND(J,4))-Z(N1)
        XR=(X1-X(N1))/W1
        YR=(Y1-Y(N1))/W2
        ZR=(Z1-Z(N1))/W3
        SF(1)=(1.-XR)*(1.-YR)*(1.-ZR)
        SF(2)=XR*(1.-YR)*(1.-ZR)
        SF(3)=XR*(1.-YR)*ZR
        SF(4)=(1.-XR)*(1.-YR)*ZR
        SF(5)=(1.-XR)*YR*(1.-ZR)
        SF(6)=XR*YR*(1.-ZR)
        SF(7)=XR*YR*ZR
        SF(8)=(1.-XR)*YR*ZR
        IF(SF(1).GE.0.AND.SF(2).GE.0.AND.SF(3).GE.0.AND.SF(4).GE.0.
     *     .AND.SF(5).GE.0.AND.SF(6).GE.0.AND.SF(7).GE.0.AND.SF(8).GE.0)
     *     RETURN
      ENDIF
 10   CONTINUE
 2    IF(NTRY.EQ.1) THEN
        IF(MIN.EQ.1) X1=2.*X(I)-X1OLD
        IF(MIN.EQ.2) Y1=2.*Y(I)-Y1OLD
        IF(MIN.EQ.3) Z1=2.*Z(I)-Z1OLD
        NTRY=2
        GO TO 1
      ENDIF
      IF(NTRY.EQ.2) THEN
        X1=X1OLD
        Y1=Y1OLD
        Z1=Z1OLD
        IF(MID.EQ.1) X1=2.*X(I)-X1OLD
        IF(MID.EQ.2) Y1=2.*Y(I)-Y1OLD
        IF(MID.EQ.3) Z1=2.*Z(I)-Z1OLD
        NTRY=3
        GO TO 1
      ENDIF
      IF(NTRY.EQ.3) THEN
        X1=X1OLD
        Y1=Y1OLD
        Z1=Z1OLD
        IF(MAX.EQ.3) THEN
          X1=2.*X(I)-X1OLD
          Y1=2.*Y(I)-Y1OLD
        ENDIF
        IF(MAX.EQ.1) THEN
          Y1=2.*Y(I)-Y1OLD
          Z1=2.*Z(I)-Z1OLD
        ENDIF
        IF(MAX.EQ.2) THEN
          Z1=2.*Z(I)-Z1OLD
          X1=2.*X(I)-X1OLD
        ENDIF
        NTRY=4
        GO TO 1
      ENDIF
      IF(NTRY.EQ.4) THEN
        X1=X1OLD
        Y1=Y1OLD
        Z1=Z1OLD
        IF(MAX.EQ.1) X1=2.*X(I)-X1OLD
        IF(MAX.EQ.2) Y1=2.*Y(I)-Y1OLD
        IF(MAX.EQ.3) Z1=2.*Z(I)-Z1OLD
        NTRY=5
        GO TO 1
      ENDIF
      X1=X1OLD
      Y1=Y1OLD
      Z1=Z1OLD
      DO 20 K=1,8
 20   SF(K)=0.
c      DO 30 JJ=1,64
c      J=NOD(I,JJ)
c     IF(J.EQ.0) GO TO 3
c     NUS=8
c     IF(ND(J,7).EQ.0) NUS=6
c     DO 30 K=1,NUS
c     IF(KD(ND(J,K)).EQ.1) THEN
c       SF(K)=1.
c       NEP=J
c       RETURN
c     ENDIF
c30   CONTINUE
 3    DO 40 K=1,8
 40   SF(K)=0.
      DO 50 JJ=1,64
      J=NOD(I,JJ)
      IF(J.EQ.0) RETURN
      NUS=8
      IF(ND(J,7).EQ.ND(J,6)) NUS=6
      IF(ND(J,5).EQ.ND(J,4)) NUS=4
      DO 50 K=1,NUS
      IF(ND(J,K).EQ.I) THEN
        SF(K)=1.
        NEP=J
        RETURN
      ENDIF
 50   CONTINUE
      RETURN
      END
      SUBROUTINE SHAPE2_3D(I,KD,ND,NE,NEP,NN,NOD,SF,X1,Y1,Z1,X,Y,Z)
      implicit none
      
      integer KD(NN),ND(NE,9),NOD(NN,64),NN,NE,I,NEP
      real*8 SF(8),X(NN),Y(NN),Z(NN),X1,Y1,Z1
      
      integer N1,N2,N3,N4,j
      real*8 XR,YR,ZR,AR,w1,w2,w3,C1,C2,C3,B1,B2,B3

      ! Yu-Li modified. 2020.04.22
      
      
      J=NEP
      N1=ND(J,1)
      IF(ND(J,7).EQ.0) THEN
        N2=ND(J,2)
        N3=ND(J,3)
        N4=ND(J,4)
      
        C1=X(N3)-X(N2)
        C2=X(N1)-X(N3)
        C3=X(N2)-X(N1)
        B1=Z(N2)-Z(N3)
        B2=Z(N3)-Z(N1)
        B3=Z(N1)-Z(N2)
        W2=Y(N4)-Y(N1)
        AR=1./(C3*B2-C2*B3)
        XR=AR*(X1-X(N1))
        YR=(Y1-Y(N1))/W2
        ZR=AR*(Z1-Z(N1))
        SF(1)=(1.+B1*XR+C1*ZR)*(1.-YR)
        SF(2)=(B2*XR+C2*ZR)*(1.-YR)
        SF(3)=(B3*XR+C3*ZR)*(1.-YR)
        SF(4)=(1.+B1*XR+C1*ZR)*YR
        SF(5)=(B2*XR+C2*ZR)*YR
        SF(6)=(B3*XR+C3*ZR)*YR
      ELSE
        N2=ND(J,2)
        N3=ND(J,5)
        N4=ND(J,4)
        
        W1=X(N2)-X(N1)
        W2=Y(N3)-Y(N1)
        W3=Z(N4)-Z(N1)
        XR=(X1-X(N1))/W1
        YR=(Y1-Y(N1))/W2
        ZR=(Z1-Z(N1))/W3
        SF(1)=(1.-XR)*(1.-YR)*(1.-ZR)
        SF(2)=XR*(1.-YR)*(1.-ZR)
        SF(3)=XR*(1.-YR)*ZR
        SF(4)=(1.-XR)*(1.-YR)*ZR
        SF(5)=(1.-XR)*YR*(1.-ZR)
        SF(6)=XR*YR*(1.-ZR)
        SF(7)=XR*YR*ZR
        SF(8)=(1.-XR)*YR*ZR
      ENDIF
      
      RETURN
      END
      
      subroutine find_elem_3D(x5,y5,z5,x,y,z,nnode,nelem,nodmat,nodel,
     & locate,v2,v3,ii,nep)
      implicit none
      
      integer nelem,nnode,nodmat(nelem,9),nodel(nnode,64),
     & locate(nnode),ii,nep
      real*8 x(nnode),y(nnode),z(nnode),x5,y5,z5,v2,v3
      
      integer i,j,k,m,n
      integer n1,n2,n3,n4
      real*8 x1,y1,z1,x2,y2,z2,x3,y3,z3,x4,y4,z4
      integer nus,nearest_elem,nearest_node,sta,sen,pn,ftype
      real*8 area,area2,area3,area4,dist_min,dist

      ! Yu-Li modified. 2020.04.22
      
      ftype=0
      if(v2<=0 .and. v3<=0) then
          sta=nodel(ii,locate(ii))
          sen=1
          pn=-1
      elseif(v2>0 .and. v3>0) then
          sta=nodel(ii,1)
          sen=nelem
          pn=1
      elseif(v2<=0 .and. v3>0) then
          sta=nodel(ii,1)
          sen=nelem
          pn=1
          ftype=3 ! for the z=max boundary
      elseif(v2>0 .and. v3<=0) then
          sta=nodel(ii,locate(ii))
          sen=1
          pn=-1
          ftype=4 ! for the z=min boundary
      endif
      
999   continue
      dist_min=99999999
      do i=sta,sen,pn
          
          nus=8
          IF(NODMAT(i,7).EQ.NODMAT(i,6)) NUS=6
          IF(NODMAT(i,5).EQ.NODMAT(i,4)) NUS=4
          
          if(nus==8) then
              n1=nodmat(i,1)
              !n2=nodmat(i,5)
              n3=nodmat(i,7)
          
              x1=x(n1)
              y1=y(n1)
              z1=z(n1)
              !x2=x(n2)
              !y2=y(n2)
              !z2=z(n2)
              x3=x(n3)
              y3=y(n3)
              z3=z(n3)
              
              !if(x5>=x1 .and. y5>=y1 .and. x5<=x3 .and. y5<=y3) then
              if(x5>=x1 .and. y5>=y1 .and. z5>=z1) then
                if(x5<=x3 .and. y5<=y3 .and. z5<=z3) then
                  nep=i
                  return
                endif
              endif
          elseif(nus==6) then
              n1=nodmat(i,1)
              n2=nodmat(i,2)
              n3=nodmat(i,3)
              n4=nodmat(i,4)
          
              x1=x(n1)
              y1=y(n1)
              z1=z(n1)
              x2=x(n2)
              y2=y(n2)
              !z2=z(n2)
              x3=x(n3)
              y3=y(n3)
              !z3=z(n3)
              !x4=x(n4)
              !y4=y(n4)
              z4=z(n4)
              
              if(z5>=z1 .and. z5<=z4) then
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
          elseif(nus==4) then
              write(*,*) '!!!!!!!!!!! Need to code nus=4 !!!!!!!!!!!'
              stop
          endif
          
          ! If out side the domain
          dist=sqrt((x5-x1)**2+(y5-y1)**2+(z5-z1)**2)
          if(dist<dist_min) then
              dist_min=dist
              nearest_elem=i
          endif
      enddo
      
      if(ftype==3) then ! for the z=max boundary
          sta=nelem
          sen=1
          pn=-1
          
          ftype=0
          goto 999
      elseif(ftype==4) then ! for the z=min boundary
          sta=1
          sen=nelem
          pn=1
          
          ftype=0
          goto 999
      endif
      
      ! If out side the domain, use the nearest element and node
      !!! It is better to use the nearest point, but is difficult to program it !!!
      nep=nearest_elem
      ! Fine the nearest node
      dist_min=99999999
      nus=8
      IF(NODMAT(nep,7).EQ.NODMAT(nep,6)) NUS=6
      IF(NODMAT(nep,5).EQ.NODMAT(nep,4)) NUS=4
      do i=1,nus
          n=nodmat(nep,i)
          x1=x(n)
          y1=y(n)
          z1=z(n)
          
          dist=sqrt((x5-x1)**2+(y5-y1)**2+(z5-z1)**2)
          if(dist<dist_min) then
              dist_min=dist
              nearest_node=n
          endif
      enddo
      x5=x(nearest_node)
      y5=y(nearest_node)
      z5=z(nearest_node)
      
      return
      endsubroutine
      
      subroutine find_elem2_3D(x5,y5,z5,x,y,z,nnode,nelem,nodmat,nep,
     & nx,ny,nz,CompElemCenter2,CompElemCenterValue,
     & maxx,minx,maxy,miny,maxz,minz)
      implicit none
      
      integer nelem,nnode,nodmat(nelem,9),nep
      real*8 x(nnode),y(nnode),z(nnode),x5,y5,z5
      
      integer i,j,k,m,n
      real*8 x1,y1,z1
      real*8 maxx,minx,maxy,miny,maxz,minz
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
      dist_min=99999999
      do i=1,nz
          dist=abs(z5-CompElemCenterValue(i,3))
          if(dist<dist_min) then
              dist_min=dist
              nearest_elem(3)=i
          endif
      enddo
      
      nep=CompElemCenter2(nearest_elem(1),nearest_elem(2),
     & nearest_elem(3))
      
      ! Check whether x5,y5,z5 is in the domain or not.
      ! Assume brick domain
      if(x5>maxx .or. x5<minx .or. y5>maxy .or. y5<miny
     & .or. z5>maxz .or. z5<minz) then
          continue
      else
          return
      endif
      
      ! If out side the domain, replace x5, y5, z5 to the nearest node
      ! Fine the nearest node
      dist_min=99999999
      nus=8
      IF(NODMAT(nep,7).EQ.NODMAT(nep,6)) NUS=6
      IF(NODMAT(nep,5).EQ.NODMAT(nep,4)) NUS=4
      do i=1,nus
          n=nodmat(nep,i)
          x1=x(n)
          y1=y(n)
          z1=z(n)
          
          dist=sqrt((x5-x1)**2+(y5-y1)**2+(z5-z1)**2)
          if(dist<dist_min) then
              dist_min=dist
              nearest_node=n
          endif
      enddo
      x5=x(nearest_node)
      y5=y(nearest_node)
      z5=z(nearest_node)
      
      return
      endsubroutine
      



