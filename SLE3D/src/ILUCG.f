!*==ilucg.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- this subroutine solves sparse asymmetric system of equations. AX=B
C***********************************************************************
 
       SUBROUTINE ILUCG(A,Aa,B,Eps,loc,Mb,Nc,Nd,Nn,Nt,P,Q,R,S,X,Xinit,
     *   printmessage)
      use sle_solver

      IMPLICIT NONE
      EXTERNAL :: printmessage
      REAL*8 alden , alnum , alpha , beta , betnum , Eps , err ,
     &     err0 , sum , sum0 , sumx , Xinit
      INTEGER i , Il , itmax , j , jk , k , kount , lk , Mb ,
     &         Nc , Nd , nj , nk , nl , Nn , Nt,loc(nn)
C*** End of declarations inserted by SPAG
 

      LOGICAL retlog
      integer mkl_info
      REAL*8 A , Aa , B , P , Q , R , S , X
      CHARACTER*128 string
      DIMENSION A(Nn,Mb) , Aa(Nn,Mb) , B(Nn) , Il(Nn) , Nc(Nn,Mb) ,
     &          Nd(Nn) , Nt(Nn) , P(Nn) , Q(Nn) , R(Nn) , S(Nn) ,
     &          X(Nn) , Xinit(Nn)
 !	Modified By Jianwei Xiang, Define small number as 0
	REAL(8), PARAMETER :: dalta = 1.d-10
      if(use_mkl()) then
        call pardiso_solve(A,B,Mb,Nc,Nt,Nn,mkl_info)
        if(mkl_info==0) return
      endif
      kount = 0
      itmax = 1.1*Nn
C--   store the coefficient matrix in a new location for LU
C     decomposition
      DO i = 1 , Nn
        DO j = 1 , Mb
          Aa(i,j) = A(i,j)
        ENDDO
      ENDDO
C--   approximate LU decomposition of the sparse matrix AA
      DO i = 1 , Nn
        Il(i) = 0
      ENDDO
      DO i = 1 , Nn
        IF ( Nd(i)/=1 ) THEN
          DO j = Nd(i) , Nt(i)
            nj = Nc(i,j)
            DO k = 1 , Nd(i) - 1
              nk = Nc(i,k)
              DO jk = Nd(nk) + 1 , Nt(nk)
                IF ( Nc(nk,jk)==nj ) THEN
                  Aa(i,j) = Aa(i,j) - Aa(i,k)*Aa(nk,jk)
                  GOTO 10
                ENDIF
              ENDDO
 10         ENDDO
          ENDDO
        ENDIF
        IF ( Nd(i)/=Nt(i) ) THEN
          DO j = Nd(i) + 1 , Nt(i)
            nj = Nc(i,j)
            Il(nj) = Il(nj) + 1
            nl = Nc(nj,Il(nj))
            IF ( Il(nj)/=1 ) THEN
              DO k = 1 , Il(nj) - 1
                nk = Nc(nj,k)
                DO lk = Nd(nk) + 1 , Nt(nk)
                  IF ( Nc(nk,lk)==nl ) THEN
                    Aa(nj,Il(nj)) = Aa(nj,Il(nj)) - Aa(nj,k)*Aa(nk,lk)
                    GOTO 15
                  ENDIF
                ENDDO
 15           ENDDO
            ENDIF
            Aa(nj,Il(nj)) = Aa(nj,Il(nj))/Aa(i,Nd(i))
          ENDDO
        ENDIF
      ENDDO
C--   initial guess and corresponding error
      sum0 = 0.
      DO i = 1 , Nn
        X(i) = Xinit(i)
        sum0 = sum0 + ABS(Xinit(i))
      ENDDO
	!modified by jianwei xiang, from sum0==0 
      IF ( abs(sum0)< dalta ) sum0 = 1.0
      err0 = 0.
      DO i = 1 , Nn
        sum = 0.
        DO j = 1 , Nt(i)
          nj = Nc(i,j)
          sum = sum + A(i,j)*X(nj)
        ENDDO
        R(i) = B(i) - sum
        err0 = err0 + DABS(R(i))
      ENDDO
      IF ( err0/sum0>=Eps ) THEN
        CALL LLTINV(Aa,R,Il,Mb,Nc,Nd,Nn,Nt,S)
        DO i = 1 , Nn
          Il(i) = 0
        ENDDO
        DO i = 1 , Nn
          Q(i) = 0.
          DO j = 1 , Nt(i)
            nj = Nc(i,j)
            Il(nj) = Il(nj) + 1
            Q(i) = Q(i) + A(nj,Il(nj))*S(nj)
          ENDDO
        ENDDO
C--     iteration loop starts here
 50     CONTINUE
        kount = kount + 1
C--     solution of the equations (UtU)X=B
        DO i = 1 , Nn
          Il(i) = Nd(i)
          P(i) = Q(i)
          IF ( Nd(i)/=1 ) THEN
            DO j = 1 , Nd(i) - 1
              nj = Nc(i,j)
              Il(nj) = Il(nj) + 1
              P(i) = P(i) - Aa(nj,Il(nj))*P(nj)
            ENDDO
          ENDIF
          P(i) = P(i)/Aa(i,Nd(i))
        ENDDO
        DO i = Nn , 1 , -1
          IF ( Nd(i)/=Nt(i) ) THEN
            DO j = Nd(i) + 1 , Nt(i)
              nj = Nc(i,j)
              P(i) = P(i) - Aa(i,j)*P(nj)
            ENDDO
          ENDIF
          P(i) = P(i)/Aa(i,Nd(i))
        ENDDO
C--     find the value of Alpha for optimum step length
        alnum = 0.
        alden = 0.
        DO i = 1 , Nn
          alnum = alnum + R(i)*S(i)
          alden = alden + P(i)*Q(i)
        ENDDO
        IF ( ABS(alden)>=1.E-20 ) THEN
          alpha = alnum/alden
          sumx = 0.
          DO i = 1 , Nn
            X(i) = X(i) + alpha*P(i)
            sumx = sumx + DABS(X(i))
          ENDDO
	!modified by jianwei xiang, from sumx==0
          IF ( abs(sumx) < dalta ) sumx = 1.
          err = 0.
          DO i = 1 , Nn
            sum = 0.
            DO j = 1 , Nt(i)
              nj = Nc(i,j)
              sum = sum + A(i,j)*P(nj)
            ENDDO
            R(i) = R(i) - alpha*sum
            err = err + DABS(R(i))
          ENDDO
          IF ( err/sumx>=Eps ) THEN
            CALL LLTINV(Aa,R,Il,Mb,Nc,Nd,Nn,Nt,S)
C--         find the value of Beta
            betnum = 0
            DO i = 1 , Nn
              betnum = betnum + R(i)*S(i)
            ENDDO
            IF ( ABS(alnum)>=1.E-20 ) THEN
              beta = betnum/alnum
              IF ( ABS(beta)>=Eps ) THEN
                DO i = 1 , Nn
                  Il(i) = 0
                ENDDO
                DO i = 1 , Nn
                  sum = 0
                  DO j = 1 , Nt(i)
                    nj = Nc(i,j)
                    Il(nj) = Il(nj) + 1
                    sum = sum + A(nj,Il(nj))*S(nj)
                  ENDDO
                  Q(i) = beta*Q(i) + sum
                ENDDO
                IF ( kount>itmax ) THEN
                  CALL PRINTMESSAGE(
     &                       " MAX. NO. OF ITERATIONS EXCEEDED IN ILUCG"
     &                       )
                  WRITE (string,*) 'ERROR =' , err
                  CALL PRINTMESSAGE(string)
                  !CALL PRINTMESSAGE_5(trim(adjustl(string)))
                  GOTO 100
                ENDIF
                GOTO 50
              ENDIF
            ENDIF
          ENDIF
        ENDIF
      ENDIF
 100  CONTINUE
      DO i = 1 , Nn
        B(i) = X(i)
      ENDDO
      END SUBROUTINE ILUCG
!*==lltinv.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
 
C***********************************************************************
C-- this subroutine solves the set of equations (LLt)X=B
C***********************************************************************
 
      SUBROUTINE LLTINV(A,B,Il,Mb,Nc,Nd,Nn,Nt,X)
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - A
!A INPUT  - B
!A OUTPUT - IL
!A INPUT  - MB
!A INPUT  - NC
!A INPUT  - ND
!A INPUT  - NN
!A INPUT  - NT
!A OUTPUT - X
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   ILUCG
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  I        J        NJ
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG
      INTEGER i , Il , j , Mb , Nc , Nd , nj , Nn , Nt
C*** End of declarations inserted by SPAG
	
      REAL*8 A , B , X
      DIMENSION A(Nn,Mb) , B(Nn) , Il(Nn) , Nc(Nn,Mb) , Nd(Nn) , Nt(Nn)
     &          , X(Nn)
 
      DO i = 1 , Nn
        X(i) = B(i)
        IF ( Nd(i)/=1 ) THEN
          DO j = 1 , Nd(i) - 1
            nj = Nc(i,j)
            X(i) = X(i) - A(i,j)*X(nj)
          ENDDO
        ENDIF
      ENDDO
      DO i = Nn , 1 , -1
        Il(i) = Nd(i)
        IF ( Nd(i)/=Nt(i) ) THEN
          DO j = Nd(i) + 1 , Nt(i)
            nj = Nc(i,j)
            Il(nj) = Il(nj) - 1
            X(i) = X(i) - A(nj,Il(nj))*X(nj)
          ENDDO
        ENDIF
      ENDDO
      END SUBROUTINE LLTINV
      
C**********************************************************************
C---- this subroutine solves sparse asymmetric system of equations.
c	----implemented by YYZ. 2013
C**********************************************************************
	SUBROUTINE ILUCG901(RT,GT,EPS,IADN1,MAXNB,IADT,IADD,NN,IADN,C)
	use sle_solver
	IMPLICIT REAL*8 (A-H,O-Z)
	DIMENSION R(MAXNB,NN),IAD(MAXNB,NN),IADN(NN),IADD(NN),
     !                     B(MAXNB,NN)
c	DIMENSION IADN(NN),IADD(NN)
	DIMENSION C(NN),GT(NN)
	DIMENSION IADN1(NN)
C	DIMENSION CR1(NN)
c	REAL*8, ALLOCATABLE::RT(:,:),R(:,:),B(:,:)
c	INTEGER, ALLOCATABLE::IADT(:,:),IAD(:,:)
c	ALLOCATE(RT(NN,MAXNB),IADT(NN,MAXNB),
c     C		R(MAXNB,NN),IAD(MAXNB,NN),B(MAXNB,NN))
	DIMENSION RT(NN,MAXNB),IADT(NN,MAXNB)
C	IADN1=IADN
	integer mkl_info
	if(use_mkl()) then
		call pardiso_solve(RT,GT,MAXNB,IADT,IADN,NN,mkl_info)
		if(mkl_info==0) then
			C(1:NN)=GT(1:NN)
			return
		endif
	endif
	!TRANSPORT
	DO I=1, MAXNB
		DO J=1,NN
		R(I,J)=RT(J,I)
		IAD(I,J)=IADT(J,I)
	ENDDO
	ENDDO
	CALL ILU (R,NN,MAXNB,IAD,IADN,IADD,B)
      CALL ORTHOMIN (R,C,GT,NN,MAXNB,NN,IAD,IADN,IADD,B,
     &           EPS,EPS,EPS,0,4,8000)
	DO I=1,NN
	GT(I)=C(I)
	ENDDO
	RETURN

	END

C	************************************************************************

      SUBROUTINE ILU (R,NN,MAXNB,IAD,IADN,IADD,B)

*     INCOMPLETE LOWER-UPPER DECOMPOSITION OF MATRIX R INTO B
*     ONE STEP OF GAUSSIAN ELIMINATION PERFORMED
*     DIAGONAL DOMINANCE IS ASSUMED - NO PIVOTING PERFORMED
*     REQUIRES FUNCTION DU

      IMPLICIT REAL*8 (A-H,O-Z)
c      double precision R,B
	DIMENSION R(MAXNB,NN),IAD(MAXNB,NN),IADN(NN),IADD(NN),
     !                     B(MAXNB,NN)

*     INITIALIZE B

      DO 10 I=1,NN
        DO 10 J=1,MAXNB
          B(J,I) = 0.0D0
   10 CONTINUE

*     LOOP OVER NODES

      DO 20 I=1,NN

*     DETERMINE NUMBER OF BANDS/POSITION OF DIAGONAL IN THIS ROW
        
	  N = IADN(I)
        K = IADD(I)

*     LOWER TRIANGULAR MATRIX

        DO 30 J=1,(K-1)
          SUM = R(J,I)
          ICUR = IAD(J,I)
          DO 40 L=1,(J-1)
            INODE = IAD(L,I)
            SUM = SUM - B(L,I)*DU(INODE,ICUR,NN,MAXNB,IAD,IADN,
     !              IADD,B)
   40     CONTINUE
          B(J,I) = SUM
   30   CONTINUE

*     DIAGONAL

        SUM = R(K,I)
        DO 50 L=1,(K-1)
          INODE = IAD(L,I)
          SUM = SUM - B(L,I)*DU(INODE,I,NN,MAXNB,IAD,IADN,IADD,B)
   50   CONTINUE
        D = 1.0D0/SUM
        B(K,I) = D

*     UPPER TRIANGULAR MATRIX
*       - ACTUALLY D*U TO OBTAIN UNIT DIAGONAL

        DO 60 J=(K+1),N
          SUM = R(J,I)
          ICUR = IAD(J,I)
          DO 70 L=1,(K-1)
            INODE = IAD(L,I)
            SUM = SUM - B(L,I)*DU(INODE,ICUR,NN,MAXNB,IAD,IADN,
     !             IADD,B)
   70     CONTINUE
          B(J,I) = D*SUM
   60   CONTINUE

   20 CONTINUE

      RETURN
      END
C	************************************************************************

      FUNCTION DU (I,INODE,NN,MAXNB,IAD,IADN,IADD,B)

*     SEARCHES THE I'TH ROW OF THE UPPER DIAGONAL MATRIX
*     FOR AN ADJACENCY TO THE NODE 'INODE'

*     RETURNS CORRESPONDING VALUE OF B (OR ZERO)

      IMPLICIT REAL*8 (A-H,O-Z)
c      DOUBLE PRECISION B
	DIMENSION IAD(MAXNB,NN),IADN(NN),IADD(NN),B(MAXNB,NN)

      TEMP = 0.0D0
      N = IADN(I)
      K = IADD(I)

      IF (I.EQ.INODE) THEN
        TEMP = 1.0D0
        GO TO 20
      ENDIF

      DO 10 J=(K+1),N
        IF (INODE.EQ.IAD(J,I)) THEN
          TEMP = B(J,I)
          GO TO 20
        ENDIF
   10 CONTINUE

   20 CONTINUE
      DU = TEMP

      RETURN
      END
************************************************************************

      SUBROUTINE ORTHOMIN (R,C,GT,NN,MAXNB,MAXNN,IAD,IADN,IADD,B,
     !           ECNVRG,RCNVRG,ACNVRG,NORTH,MNORTH,MAXIT)
c                !VRV,RES,RQI,RQ,Q,QI,RQIDOT,

*     ORTHOMIN OR CONJUGATE GRADIENT ACCELERATION/SOLUTION

*     CONJUGATE GRADIENT (SYMMETRIC MATRIX) IF NORTH=0
*     (HOWEVER, NOTE THAT MNORTH MUST BE AT LEAST 1)

*     REQUIRES FUNCTIONS SDOT,SDOTK,SNRM
*     REQUIRES SUBROUTINES LUSOLV,MATM2,SAXPYK,SCOPY,SCOPYK 

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION R,C,GT,B,RES,VRV,RQI,RQ,Q,QI,RQIDOT,ECNVRG,
c     !                 RCNVRG,ACNVRG
      DIMENSION R(MAXNB,NN),C(NN),GT(NN),IAD(MAXNB,NN),
     !          IADN(NN),IADD(NN),B(MAXNB,NN),VRV(NN),RES(NN),
     !          RQI(MAXNN,MNORTH),RQ(NN),Q(NN),RQIDOT(MNORTH),
     !          QI(MAXNN,MNORTH)

*     INITIALIZE RESIDUAL VECTOR      
	CALL MATM2(RES,R,C,NN,IAD,IADN,MAXNB)      
*     Solution for homogeneous system of equations - Modified by Simunek
      iHomog=0
      DO 10 I=1,NN
        RES(I)=GT(I)-RES(I)
        if(abs(GT(i)).gt.1.d-300) iHomog=1 
   10 CONTINUE      
      if(iHomog.eq.0) then
        do 11 i=1,NN
	    C(i)=GT(i)
   11   continue
       return
      end if     

*     LOOP OVER A MAXIMUM OF MAXIT ITERATIONS

      NORCUR=0

      DO 100 ITER=1,MAXIT

*     INVERT LOWER/UPPER MATRICES

        CALL SCOPY (NN,RES,VRV)

        CALL LUSOLV (NN,MAXNB,IAD,IADN,IADD,B,VRV)

*     COPY V INTO Q

        CALL SCOPY (NN,VRV,Q)

*     CALCULATE PRODUCT OF R AND V

        CALL MATM2 (VRV,R,Q,NN,IAD,IADN,MAXNB)

*     COPY vRV INTO RQ

        CALL SCOPY (NN,VRV,RQ)

*     RES V DOT PRODUCT (CONJUGATE GRADIENT)

        IF (NORTH.EQ.0) THEN

          DOT = SDOT(NN,RES,Q)
          IF (NORCUR.EQ.0) RESV = DOT

        ENDIF

*     LOOP OVER PREVIOUS ORTHOGONALIZATIONS

        K = 1

   20   IF (K.GT.NORCUR) GO TO 30

*     DETERMINE WEIGHTING FACTOR (CONJUGATE GRADIENT)

          IF (NORTH.EQ.0) THEN

            ALPHA = DOT/RESV
            RESV = DOT

*     DETERMINE WEIGHTING FACTOR (ORTHOMIN)

          ELSE

            DOT = SDOTK(NN,K,RQI,VRV,MAXNN,MNORTH)
            ALPHA = -DOT/RQIDOT(K)

          ENDIF

*     SUM TO OBTAIN NEW Q AND RQ

          CALL SAXPYK (NN,ALPHA,K,QI,Q,MAXNN,MNORTH)
          CALL SAXPYK (NN,ALPHA,K,RQI,RQ,MAXNN,MNORTH)

          K = K + 1
          GO TO 20
   30   CONTINUE

*     CALCULATE WEIGHTING FACTOR (CONJUGATE GRADIENT)

        IF (NORTH.EQ.0) THEN

          DOT = SDOT(NN,Q,RQ)
          OMEGA = RESV/DOT

*     CALCULATE WEIGHTING FACTOR (ORTHOMIN)

        ELSE

          DOT = SDOT(NN,RES,RQ)
          RQNORM = SDOT(NN,RQ,RQ)
          OMEGA = DOT/RQNORM

        ENDIF

*     SAVE VALUES FOR FUTURE ORTHOGONALIZATIONS

        NORCUR = NORCUR + 1
        IF (NORCUR.GT.NORTH) NORCUR = 1

        CALL SCOPYK (NN,NORCUR,Q,QI,MAXNN,MNORTH)
        CALL SCOPYK (NN,NORCUR,RQ,RQI,MAXNN,MNORTH)
        ! yu-li corrected start
        !RQIDOT(NORCUR) = RQNORM
        IF (NORTH/=0) RQIDOT(NORCUR) = RQNORM
        ! yu-li corrected end
 
*     UPDATE SOLUTION/RESIDUAL VECTORS

        CALL SAXPYK (NN,OMEGA,NORCUR,QI,C,MAXNN,MNORTH)
        CALL SAXPYK (NN,-OMEGA,NORCUR,RQI,RES,MAXNN,MNORTH)

*     DETERMINE CONVERGENCE PARAMETERS

        RESMAX = SNRM(NN,RES)
        DXNORM = DABS(OMEGA)*SNRM(NN,Q)
        CNORM = SNRM(NN,C)
        XRATIO = DXNORM/CNORM

*     ITERATION (DEBUG) OUTPUT

*     STOP ITERATING IF CONVERGED

        IF (RESMAX.LT.ECNVRG) GO TO 200
        IF (XRATIO.LT.RCNVRG) GO TO 200
        IF (DXNORM.LT.ACNVRG) GO TO 200

  100 CONTINUE

*     TERMINATE IF TOO MANY ITERATIONS

      WRITE (* ,602) MAXIT,RESMAX,XRATIO,DXNORM
c      WRITE (70,602) MAXIT,RESMAX,XRATIO,DXNORM

 602  FORMAT (///5X,'ORTHOMIN TERMINATES -- TOO MANY ITERATIONS',
     *          /8X,'MAXIT  = ',I5,
     *          /8X,'RESMAX = ',E12.4,
     *          /8X,'XRATIO = ',E12.4,
     *          /8X,'DXNORM = ',E12.4)

      !STOP
      !pause
      
  200 CONTINUE

*     RETURN NUMBER OF ITERATIONS REQUIRED

      ITERP = ITER
      RETURN
      END

************************************************************************

      SUBROUTINE LUSOLV (NN,MAXNB,IAD,IADN,IADD,B,VRV)

*     LOWER DIAGONAL MATRIX INVERSION BY FORWARD SUBSTITUTION
*     UPPER DIAGONAL MATRIX INVERSION BY BACKWARD SUBSTITUTION
*     LOWER/UPPER MATRICES ARE IN B
*     RIGHT-HAND-SIDE VECTOR IS IN VRV AT START
*     'SOLUTION' IS RETURNED IN VRV UPON EXIT

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION B,VRV
      DIMENSION IAD(MAXNB,NN),IADN(NN),IADD(NN),B(MAXNB,NN),
     !           VRV(NN)

*     LOWER INVERSION

      DO 20 I=1,NN
        SUM = VRV(I)
        K = IADD(I)
        DO 30 J=1,(K-1)
          INODE = IAD(J,I)
          SUM = SUM - B(J,I)*VRV(INODE)
   30   CONTINUE        
        VRV(I) = B(K,I)*SUM
   20 CONTINUE

*     UPPER INVERSION

      DO 40 I=NN,1,-1
        SUM = VRV(I)
        N = IADN(I)
        K = IADD(I)
        DO 50 J=(K+1),N
          INODE = IAD(J,I)
          SUM = SUM - B(J,I)*VRV(INODE)
   50   CONTINUE

        VRV(I) = SUM

   40 CONTINUE

      RETURN
      END

************************************************************************

      SUBROUTINE MATM2 (S1,R,P,NN,IAD,IADN,MAXNB)

*     MULTIPLY MATRIX R BY VECTOR P TO OBTAIN S1

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION R,P,S1
      DIMENSION S1(NN),P(NN),R(MAXNB,NN),IAD(MAXNB,NN),
     !            IADN(NN)
      
	DO I=1,NN
        SUM=0.0D0
        M=IADN(I)          
        DO J=1,M
          INODE=IAD(J,I)
          SUM=SUM+R(J,I)*P(INODE)	    
        enddo
        S1(I)=SUM	        	  
	enddo      
	RETURN
      END

************************************************************************

      FUNCTION SDOT (NN,R,B)

*     OBTAIN DOT PRODUCT OF R AND B

      IMPLICIT REAL*8 (A-H,O-Z)
c	double precision R,B	
      DIMENSION R(NN),B(NN)

      SDOT = 0.0D0
      DO 100 L=1,NN
        SDOT = SDOT + R(L)*B(L)
  100 CONTINUE

      RETURN
      END

************************************************************************

      FUNCTION SDOTK (NN,K,R,B,MAXNN,MNORTH)

*     OBTAIN DOT PRODUCT OF R AND B

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION B	
      DIMENSION R(MAXNN,MNORTH),B(NN)

      SDOTK = 0.0D0
      DO 100 L=1,NN
        SDOTK = SDOTK + R(L,K)*B(L)
  100 CONTINUE

      RETURN
      END

************************************************************************

      FUNCTION SNRM (NN,R)

*     COMPUTE MAXIMUM NORM OF R

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION R
      DIMENSION R(NN)

      SNRM = 0.0D0
      DO 100 L=1,NN
        TEMP = DABS(R(L))
        IF (TEMP.GT.SNRM) SNRM = TEMP
  100 CONTINUE

      RETURN
      END

************************************************************************

      SUBROUTINE SAXPYK (NN,SA,K,FX,FY,MAXNN,MNORTH)

*     MULTIPLY VECTOR FX BY SCALAR SA AND ADD TO VECTOR FY

      IMPLICIT REAL*8 (A-H,O-Z)
c	DOUBLE PRECISION FY
      DIMENSION FX(MAXNN,MNORTH),FY(NN)

      IF (NN.GT.0) THEN
        DO 100 I=1,NN
           FY(I) = SA*FX(I,K) + FY(I)
  100   CONTINUE
      ENDIF

      RETURN
      END

************************************************************************

      SUBROUTINE SCOPY (NN,FX,FY)

*     COPY VECTOR FX INTO VECTOR FY

      IMPLICIT REAL*8 (A-H,O-Z)
clinlin	DOUBLE PRECISION FX,FY  !!!!!!
      DIMENSION FX(NN),FY(NN)

      IF (NN.GT.0) THEN
        DO 100 I=1,NN
           FY(I) = FX(I)
  100   CONTINUE
      ENDIF

      RETURN
      END

************************************************************************

      SUBROUTINE SCOPYK (N,K,FX,FY,MAXNN,MNORTH)

*     COPY VECTOR FX INTO VECTOR FY

      IMPLICIT REAL*8 (A-H,O-Z)
      DIMENSION FX(N),FY(MAXNN,MNORTH)
      IF (N.GT.0) THEN
        DO 100 I=1,N
           FY(I,K) = FX(I)
  100   CONTINUE
      ENDIF
      RETURN
      END
