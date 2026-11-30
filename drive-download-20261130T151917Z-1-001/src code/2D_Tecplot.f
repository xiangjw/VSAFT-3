
C***********************************************************************
C-- this subroutine prints out the results at desired time steps
C***********************************************************************
 
      SUBROUTINE OUTPUT(C,Kp,Nb,Nc,Nn,No,Np,P,Q,Q1,Q2,T,X,Y,Iprint,
     &                  Nelem,Time,Nodmat,kfltyp,nout,timep,p1)
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - C
!A INPUT  - KP
!A INPUT  - NB
!A INPUT  - NC
!A INPUT  - NN
!A INPUT  - NO
!A INPUT  - NP
!A INPUT  - P
!A INPUT  - Q
!A INPUT  - Q1
!A INPUT  - Q2
!A INPUT  - T
!A INPUT  - X
!A INPUT  - Y
!A INPUT  - IPRINT
!A INPUT  - NELEM
!A INPUT  - TIME
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MAINSB
! modifies    ** NOTHING **
! uses value  ** NOTHING **
! local vars  I        N
! uses PARAMs *** NONE ****
!*++********************************************************************
C*** Start of declarations inserted by SPAG

      REAL*8 C , P , Q , Q1 , Q2 , T , Time , X , Y,timep,p1(Nn)
      INTEGER i,Iprint , Kp , n , Nb , Nc , Nelem , Nn , No , Np,Nodmat
      integer kfltyp,nout !JX,
C*** End of declarations inserted by SPAG
	
      DIMENSION C(Nc) , Nb(Np) , P(Nn) , Q(Nn) , Q1(Nn) , Q2(Nn) ,
     &          T(Nn) , X(Nn) , Y(Nn), Nodmat(Nelem,9)
 
      if(nout==1) then
      IF ( Nc==1 ) THEN
        IF ( No==1 ) THEN
          WRITE (11,1101)
          WRITE (11,1102) (n,P(n),n = 1,Nn)
          WRITE (11,1103)
          WRITE (11,1104) (Nb(n),Q(Nb(n)),n = 1,Np)
        ENDIF
      ELSEIF ( Kp==4 ) THEN
        IF ( No==1 ) THEN
          WRITE (11,1105)
          WRITE (11,1106) (n,P(n),C(n),n = 1,Nn)
          WRITE (11,1103)
          WRITE (11,1104) (Nb(n),Q(Nb(n)),n = 1,Np)
        ENDIF
      ELSEIF ( No==1 ) THEN
        WRITE (11,1107)
        WRITE (11,1102) (n,C(n),n = 1,Nn)
      ENDIF
      endif
C--   Write the nodal values of all variables in the plot file
C     modified by Jim Yeh 3/22 to include time for zone title.
C
c	modified by Jianwei xiang for triangle output
      IF ( Iprint==0 ) THEN
          WRITE (2,'(a)') 'title = "  "'
          WRITE (2,'(a)') 'variables = "x","y","p","H",
     &"moisture","fluxx","fluxy","conc."'
		  if(Nodmat(1,3)==Nodmat(1,4) .OR. Nodmat(1,4)==0 ) then
		    WRITE (2,1108)  Time , Nn , Nelem 
		  else
            !WRITE (2,1109)  Time ,  Nn ,  Nelem 
            WRITE (2,1112)  Time ,  Nn ,  Nelem ,Time
		  endif
      ELSE
		  if(Nodmat(1,3)==Nodmat(1,4) .OR. Nodmat(1,4)==0 ) then
	      WRITE (2,1110)  Time , Nn , Nelem 
		  else
            !WRITE (2,1111) Time ,  Nn , Nelem 
            WRITE (2,1113) Time ,  Nn , Nelem ,Time
		  endif
      ENDIF
      
      IF ( Nc==1 ) THEN
        IF ( Iprint==0 ) THEN
          if(kfltyp>0) then
            DO i = 1 , Nn
            WRITE (2,99001) X(i) , Y(i) , P(i) , y(i)+p(i), T(i) , Q1(i) 
     &           , Q2(i),0.0
            ENDDO
          else
            DO i = 1 , Nn
                WRITE (2,99001) X(i),Y(i),P(i),P(i),T(i),Q1(i), 
   !   WRITE (2,99001) X(i),Y(i),(P(i)-p1(i))/(time-timep),
   !~  & P(i),T(i),Q1(i),     
     &           Q2(i),0.0
            ENDDO
          endif
        else
          if(kfltyp>0) then
            DO i = 1 , Nn
              WRITE (2,99001) P(i),y(i)+p(i),T(i),Q1(i),Q2(i),0.0
            ENDDO
          else
            DO i = 1 , Nn
              WRITE (2,99001) P(i),P(i),T(i),Q1(i),Q2(i),0.0
    !  WRITE (2,99001) (P(i)-p1(i))/(time-timep),
    ! & P(i),T(i),Q1(i),Q2(i),0.0
            ENDDO
          endif
        endif
      ELSE
C----------------------end of modification by Yeh-------------------
  !      if(Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) then   !JSC, quote this line
        IF ( Iprint==0 ) THEN
          if(kfltyp>0) then
	      DO i = 1 , Nn
                WRITE (2,99001) X(i),Y(i),P(i),p(i)+y(i),T(i),
     &                    Q1(i),Q2(i),C(i)
            ENDDO
	    else
	      DO i = 1 , Nn
                WRITE (2,99001) X(i),Y(i),P(i),p(i),T(i),
     &                    Q1(i),Q2(i),C(i)
            ENDDO
          endif
        else
          if(kfltyp>0) then
	      DO i = 1 , Nn
                WRITE (2,99001) P(i),p(i)+y(i),T(i),Q1(i),Q2(i),C(i)
            ENDDO
	    else
	      DO i = 1 , Nn
                WRITE (2,99001) P(i),p(i),T(i),Q1(i),Q2(i),C(i)
            ENDDO
          endif
        endif
      ENDIF
 
      RETURN
99001 FORMAT (8E15.6E3)
 1101 FORMAT (////,'0',6('  NODE   PRESS HEAD  '),//)
 1108 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle')
 1110 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1')
 1109 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral')
 1111 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1')
 1112 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,solutiontime=',E14.6)
 1113 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1,
     &     solutiontime=',E14.6)

 1102 FORMAT (6(I6,E14.5,2X))
 1103 FORMAT (///,' DISCHARGE VALUES AT BOUNDARY NODES --',///,
     &        6('  NODE    DISCHARGE  '),/)
 1104 FORMAT (6(I6,E15.5,1X))
 1105 FORMAT (////,'0',4('  NODE   PRESS HEAD   CONCNTRTN  '),//)
 1106 FORMAT (4(I6,2E14.5))
 1107 FORMAT (////,'0',6('  NODE   CONCNTRTN   '),//)
      END SUBROUTINE OUTPUT
!*==shape.spg  processed by SPAG 6.50Rc at 12:25 on  1 Mar 2004
      SUBROUTINE OUTPUT2(C,Kp,Nb,Nc,Nn,No,Np,P,Q,Q1,Q2,T,X,Y,Iprint,
     &                  Nelem,Time,Nodmat,kfltyp,nout,timep,p1)
      IMPLICIT NONE

      REAL*8 C,P,Q,Q1,Q2,T,Time,X,Y,timep,p1(Nn),oldQ1(nn),oldQ2(nn)
      INTEGER i,Iprint,Kp,n,Nb,Nc,Nelem,Nn,No,Np,Nodmat
      integer kfltyp,nout
	
      DIMENSION C(Nc),Nb(Np),P(Nn),Q(Nn),Q1(Nn),Q2(Nn),
     &          T(Nn),X(Nn),Y(Nn),Nodmat(Nelem,9)
 
C--   Write the nodal values of all variables in the plot file
C     modified by Jim Yeh 3/22 to include time for zone title.
C
c	modified by Jianwei xiang for triangle output
      IF ( Iprint==0 ) THEN
          WRITE (2,'(a)') 'title = "  "'
          WRITE (2,'(a)') 'variables = "x","y","p","dp/dt",
     &"fluxx","fluxy","dq1/dt","dq2/dt"'
          WRITE (2,1112)  Time ,  Nn ,  Nelem ,Time
      ELSE
          WRITE (2,1113) Time ,  Nn , Nelem ,Time
      ENDIF
      
      open(988,file='oldq.dat')
      do i=1,nn
          read(988,*) oldQ1(i),oldQ2(i)
      enddo
      close(988)
      
      IF ( Nc==1 ) THEN
        IF ( Iprint==0 ) THEN
          if(kfltyp>0) then
            DO i = 1 , Nn
            WRITE (2,99001) X(i) , Y(i) , P(i) , y(i)+p(i), T(i) , Q1(i) 
     &           , Q2(i),0.0
            ENDDO
          else
            DO i = 1 , Nn
                !WRITE (2,99001) X(i),Y(i),P(i),P(i),T(i),Q1(i), 
                  WRITE (2,99001) X(i),Y(i),
     & P(i),(P(i)-p1(i))/(time-timep),
     & Q1(i),Q2(i),
     & (Q1(i)-oldQ1(i))/(time-timep),(Q2(i)-oldQ2(i))/(time-timep)
            ENDDO
          endif
        else
          if(kfltyp>0) then
            DO i = 1 , Nn
              WRITE (2,99001) P(i),y(i)+p(i),T(i),Q1(i),Q2(i),0.0
            ENDDO
          else
            DO i = 1 , Nn
              !WRITE (2,99001) P(i),P(i),T(i),Q1(i),Q2(i),0.0
              WRITE (2,99001) P(i),(P(i)-p1(i))/(time-timep),
     & Q1(i),Q2(i),
     & (Q1(i)-oldQ1(i))/(time-timep),(Q2(i)-oldQ2(i))/(time-timep)
            ENDDO
          endif
        endif
      ELSE

      ENDIF
      
      open(988,file='oldq.dat')
      do i=1,nn
          write(988,*) Q1(i),Q2(i)
      enddo
      close(988)
      
      RETURN
99001 FORMAT (20E15.6E3)
 1101 FORMAT (////,'0',6('  NODE   PRESS HEAD  '),//)
 1108 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle')
 1110 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1')
 1109 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral')
 1111 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1')
 1112 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,solutiontime=',E14.6)
 1113 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1,
     &     solutiontime=',E14.6)

 1102 FORMAT (6(I6,E14.5,2X))
 1103 FORMAT (///,' DISCHARGE VALUES AT BOUNDARY NODES --',///,
     &        6('  NODE    DISCHARGE  '),/)
 1104 FORMAT (6(I6,E15.5,1X))
 1105 FORMAT (////,'0',4('  NODE   PRESS HEAD   CONCNTRTN  '),//)
 1106 FORMAT (4(I6,2E14.5))
 1107 FORMAT (////,'0',6('  NODE   CONCNTRTN   '),//)
      END SUBROUTINE OUTPUT2
      
      subroutine Printout_Est_Field(x,y,nodmat,
     * nelem,nnode,nmat,NNodeMat,NodMatMat,niter,restart_niter,
     * HomoFlag,oldnmat,isize,
     * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,nflag,Rnnr_dia,
     * tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
      
      use material
      implicit none
      
      integer nelem,nnode,nmat,NNodeMat
      integer Nodmat(Nelem,9),NodMatMat(nmat,9)
      real*8 x(nnode),y(nnode)
      
      integer niter,restart_niter
      
      integer HomoFlag,oldnmat
      real*8 tmp_SATK(oldnmat,2)
      real*8 tmp_SATK2(nelem,2),Rffr_dia2(nelem)
      
      integer i,j,k,m,n
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      integer*8 isize
	real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      
      if(fflag==1) then
        if(niter==1) then
          open(unit=61,file='O-kestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(K)","Var. ln(K)","K"'
        else
          open(unit=61,file='O-kestimate.dat',ACCESS='APPEND')
        endif
        
        ! Material element.
    !    tmp_SATK = transpose(SATK_MatGrid(:,:)) ! To avoid warning message.
    !    
    !     call writeres_zone2(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    ! & tmp_SATK(:,1),Rffr_dia)
         
         ! Computational element.
         tmp_SATK2 = transpose(SATK(:,:)) ! To avoid warning message.
         do i=1,nelem
             n=nodmat(i,5)
             Rffr_dia2(i)=Rffr_dia(n)
         enddo
        
         call writeres_zone4(x,y,nodmat,nelem,nnode,
     & oldnmat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & tmp_SATK2(:,1),Rffr_dia2)
         close(61)
         
    !     open(unit=61,file='O-Rffr.dat',ACCESS='APPEND')
    !     call writeres_zone3(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    ! & Rffr,isize)
    !     close(61)
         
      endif
      
      ! Diffusivity
!      if(fflag==1) then
!        if(niter==1) then
!          open(unit=61,file='O-destimate.dat',STATUS = 'unknown')
!          write(61,'(A)') 'title="  "'           
!          write(61,'(A)') 
!     &  'Variables="x","y","Pert. ln(D)","Var. ln(D)","D"'
!        else
!          open(unit=61,file='O-destimate.dat',ACCESS='APPEND')
!        endif
!        
!        ! Material element.
!        tmp_SATK = transpose(SATK_MatGrid(:,:)) ! To avoid warning message.
!        do n=1,nmat
!          tmp_SATK(n,1)=tmp_SATK(n,1)/SS_MatGrid(n)
!          !tmp_SATK(n,2)=tmp_SATK(n,2)/SS_MatGrid(n)
!        !!! How to calculate Rddr from Rffr and Rssr? yu-li 2017.06.13
!          tmp_SATK(n,2)=0
!        enddo
!        
!         call writeres_zone2(x,y,nodmat,nelem,nnode,
!     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
!    ! & tmp_SATK(:,1),Rffr_dia)
!     & tmp_SATK(:,1),tmp_SATK(:,2))
!         
!         close(61)
!      endif
      
      if(sflag==1) then
        if(niter==1) then
          open(unit=61,file='O-sestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(Ss)","Var. ln(Ss)","Ss"'
        else
          open(unit=61,file='O-sestimate.dat',ACCESS='APPEND')
        endif
        
         ! Computational element.
         !do i=1,nelem
         !    n=nodmat(i,5)
         !    Rffr_dia2(i)=Rssr_dia(n)
         !enddo
         
         call writeres_zone2(x,y,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & SS_MatGrid,Rssr_dia)
         close(61)
      endif
      if(aflag==1) then
        if(niter==1) then
          open(unit=61,file='O-aestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(a)","Var. ln(a)","a"'
        else
          open(unit=61,file='O-aestimate.dat',ACCESS='APPEND')
        endif
        
        tmp_SATK = transpose(ALPHAK_MatGrid(:,:)) ! To avoid warning message.
        
         call writeres_zone2(x,y,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & tmp_SATK(:,1),Raar_dia)
         close(61)
      endif
      if(nflag==1) then
        if(niter==1) then
          open(unit=61,file='O-nestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(n)","Var. ln(n)","n"'
        else
          open(unit=61,file='O-nestimate.dat',ACCESS='APPEND')
        endif
        
        tmp_SATK = transpose(BETAK_MatGrid(:,:)) ! To avoid warning message.
        ! If exp model
        do n=1,nmat
          if(idm_matgrid(n)==1) tmp_SATK(n,1) = ALPHAT_MatGrid(n)
        enddo
        
         call writeres_zone2(x,y,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & tmp_SATK(:,1),Rnnr_dia)
         close(61)
      endif
      if(tsflag==1) then
        if(niter==1) then
          open(unit=61,file='O-tsestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(ts)","Var. ln(ts)","ts"'
        else
          open(unit=61,file='O-tsestimate.dat',ACCESS='APPEND')
        endif
        
         call writeres_zone2(x,y,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & WCS_MatGrid,Rtstsr_dia)
         close(61)
      endif
      if(trflag==1) then
        if(niter==1) then
          open(unit=61,file='O-trestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(tr)","Var. ln(tr)","tr"'
        else
          open(unit=61,file='O-trestimate.dat',ACCESS='APPEND')
        endif
        
         call writeres_zone2(x,y,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & WCR_MatGrid,Rtrtrr_dia)
         close(61)
      endif
      
      
      return
      endsubroutine Printout_Est_Field
!********************************************************************************!
!********************************************************************************! 
      ! Printout estimated field based on computational element.
      subroutine writeres_zone4(x,y,nodmat,nelem,nnode,
     * nmat,NodMatMat,niter,restart_niter,FileID,HomoFlag,
     * Estf,Rffr_dia)
      
      IMPLICIT NONE
	integer i,j,k,n,nelem,nnode,FileID,HomoFlag
	
      integer nodmat(nelem,5)
      real*8 x(nnode),y(nnode)
	
	integer niter
	real*8 sum,average,tmp ! yu-li corrected for distributed initial guess 2015.11.16
      
      integer nmat
      integer*8 isize
      real*8 Rffr_dia(nmat)
	real*8 Estf(nelem)
      
      Integer NNodeMat,NodMatMat(nmat,5)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      ! Restart
      integer restart_niter
      
      
    !  if(nmat==nelem) then
    !      NNodeMat=nnode
    !      do i=1,nnode
    !          material_node_number(i,1)=i
    !      enddo
    !      NodMatMat_tecplot(:,:)=NodMatMat(:,1:4)
    !  else
    !      call Convert_MaterialGrid_nodal_element_to_tecplot_format(
    ! & nodmatmat,nmat,nnode,NNodeMat,
    ! & material_node_number,NodMatMat_tecplot)
    !  endif
      
      if(niter==1) then
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',nnode,', e=',
     &  nelem,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',nnode,', e=',
     &  nelem,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      if(niter==1) then
        do n=1,nnode
          write(FileID,*) X(n)
        enddo    
        do n=1,nnode
          write(FileID,*) Y(n)
        enddo
      endif
         
      if(HomoFlag/=1) then
          ! yu-li corrected for distributed initial guess 2015.11.16 start
          sum = 0
          do n=1,nelem
               !tmp=log(Estf(n))-0.5*Rffr(n*(n+1)/2)
               tmp=log(Estf(n))
               sum = sum + tmp
          enddo
          average = sum / nelem
          ! yu-li corrected for distributed initial guess 2015.11.16 end
      
          do n=1,nelem
              !write(61,*)estf(n) ! yu-li corrected for distributed initial guess 2015.11.16
              !tmp=log(Estf(n))-0.5*Rffr(n*(n+1)/2)
              tmp=log(Estf(n))
              write(FileID,*) tmp - average ! yu-li corrected for distributed initial guess 2015.11.16
          enddo
          do n=1,nelem
              k=NodMat(n,5)
              write(FileID,*) Rffr_dia(k)
          enddo
          do n=1,nelem
              write(FileID,*) Estf(n)
          enddo 
      else ! Effective field (assume to be homogeneous)
          sum = 0
          do n=1,nelem
               !k=NodMatMat(NodMat(n,5),5)
               !tmp=log(Estf(k))-0.5*Rffr(k*(k+1)/2)
               tmp=log(Estf(n))
               sum = sum + tmp
          enddo
          average = sum / nelem
          
          do n=1,nelem
              !k=NodMatMat(NodMat(n,5),5)
              !tmp=log(Estf(k))-0.5*Rffr(k*(k+1)/2)
              tmp=log(Estf(n))
              write(FileID,*) tmp - average
          enddo
          do n=1,nelem
              k=NodMat(n,5)
              write(FileID,*) Rffr_dia(k)
          enddo
          do n=1,nelem
              !k=NodMatMat(NodMat(n,5),5)
              write(FileID,*) Estf(n)
          enddo 
      endif
      
      if(niter==1) then
          DO n = 1 , nelem
           WRITE (FileID,*) (NodMat(n,k),k = 1,4)
          ENDDO
      endif     
      
      
	return
	endsubroutine writeres_zone4

      SUBROUTINE writeres_node3(x,y,NodMat,nelem,nnode,nmat,
     & NodMatMat,niter,restart_niter,FileID,nodel,locate,
     & est,Rffr_dia)
      IMPLICIT NONE
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      INTEGER niter,nnode,nelem,nmat,Nodmat(Nelem,9)
      integer FileID,nodel(nnode,32),locate(nnode)
      REAL*8 x(nnode),y(nnode),est(nelem)
      real*8 Rffr_dia(nelem)
      
	real*8 sum,average,tmp
      real*8 est_node(nnode),Rffr_dia_node(nnode)
      
      integer i,j,k,m,n
      
      Integer NNodeMat,NodMatMat(nmat,5)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      ! Restart
      integer restart_niter
      
      
      if(nmat==nelem) then
          NNodeMat=nnode
          do i=1,nnode
              material_node_number(i,1)=i
          enddo
          NodMatMat_tecplot(:,:)=NodMatMat(:,1:4)
      else
          call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      endif
      
      ! Map material from element to node
      est_node(:)=0
      Rffr_dia_node(:)=0
      do i=1,nnode
          k=locate(i) ! Number of nearby element
          do j=1,k
              n=nodel(i,j) ! element number
              est_node(i)=est_node(i)+est(n)
              Rffr_dia_node(i)=Rffr_dia_node(i)+Rffr_dia(n)
          enddo
          est_node(i)=est_node(i)/k
          Rffr_dia_node(i)=Rffr_dia_node(i)/k
      enddo
      
          write(FileID,'(A,3XI4,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'",i=31,j=31,k=1'
          
      sum = 0
      do n=1,nelem
          !tmp=log(Est(n))-0.5*Rffr(n*(n+1)/2)
          tmp=log(Est(n))
          sum = sum + tmp
      enddo
      average = sum / nelem
          
      !if(niter<=1) then
        do n=1,nnode
          tmp=log(est_node(n))-average
          sum=0
          write(FileID,'(6(2XF13.6))') 
    ! &          x(n),y(n),tmp,Rffr_dia_node(n),est_node(n)
     &          x(n),y(n),sum,tmp,Rffr_dia_node(n),est_node(n)
        enddo
      !else
      !  do n=1,nnode
      !    tmp=log(est_node(n))-average
      !    write(FileID,'(3(2XF13.6))') tmp,Rffr_dia_node(n),est_node(n)
      !  enddo
      !endif
      
      !if(niter<=1) then
      !    DO n=1,nelem
      !      WRITE (FileID,'(4(2XI5))') (NodMat(n,k),k = 1,4)
      !    ENDDO
      !endif
      
      
      RETURN
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      ENDSUBROUTINE
!********************************************************************************!
!********************************************************************************! 
      subroutine mat_tecplot(NNodeMat,nmat,NodMat,nelem,
     &NodMatMat,x,y,nnode)
      !================================================================================!
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      !================================================================================! 
      use material
      IMPLICIT NONE
        
      real*8 x(nnode),y(nnode)
	Integer NNodeMat,nmat,NodMatMat(nmat,9)
	Integer nnode,nelem,Nodmat(Nelem,9)
	
	Integer n,k,j,i
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
	
	
      if(nmat==nelem) then
          NNodeMat=nnode
          do i=1,nnode
              material_node_number(i,1)=i
          enddo
          NodMatMat_tecplot(:,:)=NodMatMat(:,1:4)
      else
          call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      endif
      
	open(90,file='O-material_tecplot.dat')
      
      write(90,'(A)') 'title="  "'           
      write(90,'(A)') 
     &  'Variables="x","y",
     &"Kx","Ky","n","Ss",
     &"alphax","betax","alphay","betay",
     &"alpham","betam","thetas","thetar",
     &"Dlong","Dt","Dm","rhob"'
      write(90,'(A,3XI7,3XA4,3XI7,3XA)') 
     &  'zone T= "Material Field" n=',NNodeMat,', e=',
     &nmat,', datapacking=
     &block,zonetype=fequadrilateral,
     &varlocation=([3-18]=cellcentered)'
      
      j=2000    ! To avoid the problem that when data are too long, tecplot can't load into itself.
      do n=1,NNodeMat
        write(90,'(3XF12.4)',advance='no') X(material_node_number(n,1))
        if(MOD(n,j)==0) write(90,*)
      enddo 
      write(90,*)    
      do n=1,NNodeMat
        write(90,'(3XF12.4)',advance='no') Y(material_node_number(n,1))
        if(MOD(n,j)==0) write(90,*)
      enddo 
      write(90,*)    
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')SATK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')SATK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XF6.3)',advance='no')POR_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')SS_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')ALPHAK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')BETAK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')ALPHAK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')BETAK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')ALPHAT_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')BETAT_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XF6.3)',advance='no')WCS_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XF6.3)',advance='no')WCR_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')DLONG_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')DTR_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')DMOL_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')BULKD_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      
      DO n = 1 , nmat
          WRITE (90,*) (NodMatMat_tecplot(n,k),k = 1,4)
      ENDDO
      
      !close(90)
      
      return
      !================================================================================!
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      !================================================================================! 
      end subroutine mat_tecplot
      
      ! Convert material grid nodal element relationship to tecplot format
      subroutine Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      implicit none
      
      integer i,j,k,n
      integer nnode,nmat,NNodeMat,NodMatMat(nmat,9)
      
	Integer repeat,minNodMatMat,base,temp
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      
      ! Calculate number of material grid node NNodeMat.
      i=1
      material_node_number(i,1) = nodmatmat(1,1)
      i=i+1
      repeat = 0
      do n=1,nmat
        do j=1,4
            do k=1,(i-1)
                if(nodmatmat(n,j) == material_node_number(k,1)) then
                    repeat = 1
                endif
            enddo
            if(repeat==0) then
                material_node_number(i,1) = nodmatmat(n,j)
                i=i+1
            else
                repeat = 0
            endif
        enddo
      enddo
      NNodeMat = i-1 ! Not sure whether this line is needed. yuli !!! Need to be check!!!
      
      ! Reorder the material grid node number.
      i = 1
1     if(i<NNodeMat) then
        if(material_node_number(i+1,1)<material_node_number(i,1)) then
            temp = material_node_number(i+1,1)
            material_node_number(i+1,1) = material_node_number(i,1)
            material_node_number(i,1) = temp
            if(i>1) then
              i = i - 1
              goto 1
            endif
        else
            i = i + 1
            goto 1
        endif
      endif
      
      ! Reorder the node number of material grid for tecplot printout
      NodMatMat_tecplot(1:nmat,1:4) = NodMatMat(1:nmat,1:4)
      base = maxval(NodMatMat_tecplot(1:nmat,1:4)) + 10
      do i=1,NNodeMat
          minNodMatMat = minval(NodMatMat_tecplot(1:nmat,1:4))
          DO n = 1 , nmat
            do k=1,4
              if(NodMatMat(n,k)==minNodMatMat) then
                NodMatMat_tecplot(n,k) = base
              endif 
            enddo
          ENDDO
          base = base + 1
      enddo
      base = minval(NodMatMat_tecplot(1:nmat,1:4))
      DO n = 1 , nmat
        do k=1,4
          NodMatMat_tecplot(n,k) = NodMatMat_tecplot(n,k) - base + 1
        enddo
      ENDDO
      
      return
      endsubroutine Convert_MaterialGrid_nodal_element_to_tecplot_format
!********************************************************************************!
!********************************************************************************! 
      !Print out Rfh, rhofh
      subroutine PrintoutCov2(NODMAT,X,Y,
     * IDS,MXPRNT,NELEM,NNODE,nts,hdata,iout,
     * lhdata,tmax,
     * maxnhwdata,timeHdata,  !moment variables
     * fortime,nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
     & Nsourc,Nelsrc,max_nsourc,max_nhead,nctimes,
     & nmat,   !arguments related to zone are added by Rubin 
     & NNodeMat,NodMatMat,
     * MatCenter,Rhh, !20151113
     & pflag,Rph_node,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,
     & bchflag,Roh_node,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,
     & kct,ndb,kode,
     & nkl,Covoption,
     & fflag,Hfh,gf,lamdaf,Rffr_dia,Jfh,Rfh,
     & sflag,Hsh,gs,lamdas,Rssr_dia,Jsh,Rsh,
     & aflag,Hah,ga,lamdaa,Raar_dia,Jah,Rah,
     & nflag,Hnh,gn,lamdan,Rnnr_dia,Jnh,Rnh,
     & tsflag,Htsh,gts,lamdats,Rtstsr_dia,Jtsh,Rtsh,
     & trflag,Htrh,gtr,lamdatr,Rtrtrr_dia,Jtrh,Rtrh,
     & Hph,gp,lamdap,Rppr_dia,
     & nprocs,myrank)
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,nelem,nts
	integer nus,Nodmat(Nelem,9),iout
      integer i,j,k,kk,m,n
	integer IDS,MXPRNT
	real*8 X(NNODE),Y(NNODE)
	real*8 tmax

      parameter(maxnd=20000)
      
      real*8 hdata(maxnhwdata,2)
      integer lhdata(maxnhwdata)
	real*8 fortime(nts)

      integer nn
      integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499),maxnhwdaet   !yu-li changes from 100 to current number. Should be larger than "numtim". 

	real*8 timeHdata(maxnhwdata)
      
      real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata)            !zonation method is added into CovMatrix1 fuction
      real*8 Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata)
      real*8 Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      
      integer nmat,MatGridNum                   !nmat is the new variables for defining zonation 
      real*8 MatCenter(Nmat,4),Rhh(maxnhwdata,maxnhwdata)
      Integer NNodeMat,NodMatMat(nmat,9)
      
      real*8 time_start,time_end
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat),Rppr_dia(nmat)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      character*20 nstr
      integer ntpump
      real*8 pumpt(maxnd),pumptCenter(maxnd),ctp
      integer mm,mmm
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer Nsourc(nctimes)
	Integer Nelsrc(nctimes,max_nsourc),tmp_Nelsrc(1,max_nsourc)
      Integer max_nsourc,max_nhead,nctimes,kct,ndb
      character*20 VariableName
      
      ! Correlation Coefficient
      real*8 RHOfh(nmat,maxnhwdata)
      real*8 RHOsh(nmat,maxnhwdata)
      real*8 RHOph_node(nnode*ntpump,maxnhwdata)
      real*8 RHOoh_node(nnode*ntBCH,maxnhwdata)
      real*8 RHOah(nmat,maxnhwdata)
      real*8 RHOnh(nmat,maxnhwdata)
      real*8 RHOtsh(nmat,maxnhwdata)
      real*8 RHOtrh(nmat,maxnhwdata)
      
      ! Sensitivity
      real*8 Jfh(nmat,maxnhwdata)
      real*8 Jsh(nmat,maxnhwdata)
      real*8 Jph_node(nnode*ntpump,maxnhwdata)
      real*8 Joh_node(nnode*ntBCH,maxnhwdata)
      real*8 Jah(nmat,maxnhwdata)
      real*8 Jnh(nmat,maxnhwdata)
      real*8 Jtsh(nmat,maxnhwdata)
      real*8 Jtrh(nmat,maxnhwdata)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,modelBCH,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size)
      integer ntBCH
      real*8 BCHt(maxnd),BCHtCenter(maxnd),ctBCH
      ! Estimate boundary head yuli 2017.10.16
      
      real*8 tmp_Rph_node(nnode*ntpump,maxnhwdata)
      real*8 tmp_RHOph_node(nnode*ntpump,maxnhwdata)
      integer kode(nnode)
      real*8 tmp_Roh_node(nnode*ntBCH,maxnhwdata)
      real*8 tmp_RHOoh_node(nnode*ntBCH,maxnhwdata)
      
      CHARACTER*128 string
      
      ! fft
      real*8 Rffr_fft(maxnhwdata,3,nmat),Rffr_spec(maxnhwdata,3),
     & tmp_Jfh(maxnhwdata),period,amp(nmat),phase(nmat),TimeLag(nmat),
     & tmp
      
      ! KLE
      integer nkl
      real*8 Hfh(maxnhwdata,nkl),gf(nmat,nkl),lamdaf(nkl)
      real*8 Hsh(maxnhwdata,nkl),gs(nmat,nkl),lamdas(nkl)
      real*8 Hah(maxnhwdata,nkl),ga(nmat,nkl),lamdaa(nkl)
      real*8 Hnh(maxnhwdata,nkl),gn(nmat,nkl),lamdan(nkl)
      real*8 Htsh(maxnhwdata,nkl),gts(nmat,nkl),lamdats(nkl)
      real*8 Htrh(maxnhwdata,nkl),gtr(nmat,nkl),lamdatr(nkl)
      real*8 Hph(maxnhwdata,nkl),gp(nmat,nkl),lamdap(nkl)
      
      ! Rffr option
      integer Covoption
      
      
      if(Covoption==1) then
      ! Convert to sensivity
      if(fflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hfh,Jfh,gf,lamdaf,nprocs,myrank)
      if(sflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hsh,Jsh,gs,lamdas,nprocs,myrank)
      if(aflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hah,Jah,ga,lamdaa,nprocs,myrank)
      if(nflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hnh,Jnh,gn,lamdan,nprocs,myrank)
      if(tsflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Htsh,Jtsh,gts,lamdats,nprocs,myrank)
      if(trflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Htrh,Jtrh,gtr,lamdatr,nprocs,myrank)
      
      ! Convert to covariance
      if(fflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hfh,Rfh,gf,lamdaf,nprocs,myrank)
      if(sflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hsh,Rsh,gs,lamdas,nprocs,myrank)
      if(aflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hah,Rah,ga,lamdaa,nprocs,myrank)
      if(nflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hnh,Rnh,gn,lamdan,nprocs,myrank)
      if(tsflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Htsh,Rtsh,gts,lamdats,nprocs,myrank)
      if(trflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Htrh,Rtrh,gtr,lamdatr,nprocs,myrank)
      
    !  open(777,file='Jfh_pert.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdata>(2XF19.13))') 
    ! & (Jfh(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
      
      ! Rhh
      call calculate_HH(Rhh,maxnhwdata,nkl,
     & fflag,sflag,aflag,nflag,pflag,tsflag,trflag,
     & Hfh,Hsh,Hah,Hnh,Hph,Htsh,Htrh,
     & nprocs,myrank)
      
      elseif(Covoption==2) then
          
      endif
      
      if(myrank/=0) return
      
            ! Printout Jfh
            if(fflag==1) then
              VariableName='Jfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jfh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rsh
            if(sflag==1) then
              VariableName='Jsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            if(aflag==1) then
              VariableName='Jah'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jah'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            if(nflag==1) then
              VariableName='Jnh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jnh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rtsh
            if(tsflag==1) then
              VariableName='Jtsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jtsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rtrh
            if(trflag==1) then
              VariableName='Jtrh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jtrh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            
            ! Printout Rfh
            if(fflag==1) then
              VariableName='Rfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rfh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rsh
            if(sflag==1) then
              VariableName='Rsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rph
            if(pflag==1) then
              ! Place Joh into the full size matrix
              call bch_full_size_matrix(Rph_node,tmp_Rph_node,nnode,
     & nnode_pump,ntpump,maxnhwdata,node_to_be_est_pump)
              
              ! Printout
              VariableName='Rph'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rph'//trim(adjustl(nstr))//'.dat')
                if(ntpump==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,Rph_node(:,ndb+mm),timehdata(ndb+mm),notime(i),
     &61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,Rph_node(:,ndb+mm),timehdata,
     &maxnhwdaet,nob,i,notime(i),ntpump,pumpt,61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry_3d(Nsourc(1),
     &              noloc(i),1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,tmax,ids,61)
                endif
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Roh
            if(bchflag==1) then
              ! Place Joh into the full size matrix
              call bch_full_size_matrix(Roh_node,tmp_Roh_node,nnode,
     & nnode_BCH,ntBCH,maxnhwdata,node_to_be_est_BCH)
              
              ! Insert value to the node next to the boundary node.
              call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,maxnhwdata,tmp_Roh_node)
              
              ! Printout
              VariableName='Roh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Roh'//trim(adjustl(nstr))//'.dat')
                if(ntBCH==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,tmp_Roh_node(:,ndb+mm),timehdata(ndb+mm),notime(i),
     &61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,tmp_Roh_node(:,ndb+mm),timehdata,
     &maxnhwdaet,nob,i,notime(i),ntBCH,BCHt,61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry_3d(Nsourc(1),
     &              noloc(i),1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,tmax,ids,61)
                endif
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rah
            if(aflag==1) then
              VariableName='Rah'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rah'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rnh
            if(nflag==1) then
              VariableName='Rnh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rnh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rtsh
            if(tsflag==1) then
              VariableName='Rtsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rtsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rtrh
            if(trflag==1) then
              VariableName='Rtrh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rtrh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
      
        ! Printout RHOfh Correlation Coefficient
          if(fflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOfh(i,j) = 
     &Rfh(i,j)/Rffr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOfh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(sflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOsh(i,j) = 
     &Rsh(i,j)/Rssr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(pflag==1) then
              do j=1, maxnhwdata
	          do i=1,nnode*ntpump
	            RHOph_node(i,j) = 
     &Rph_node(i,j)/Rppr_node(i*(i+1)/2)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              ! Place Joh into the full size matrix
              call bch_full_size_matrix(RHOph_node,tmp_RHOph_node,nnode,
     & nnode_pump,ntpump,maxnhwdata,node_to_be_est_pump)
              
              ! Printout
              VariableName='rph'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOph'//trim(adjustl(nstr))//'.dat')
                if(ntpump==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,RHOph_node(:,ndb+mm),timehdata(ndb+mm),
     &notime(i),61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,RHOph_node(:,ndb+mm),timehdata,
     &maxnhwdaet,nob,i,notime(i),ntpump,pumpt,61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry_3d(Nsourc(1),
     &              noloc(i),1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,tmax,ids,61)
                endif
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(bchflag==1) then
              do j=1, maxnhwdata
	          do i=1,nnode_BCH*ntBCH
	            RHOoh_node(i,j) = 
     &Roh_node(i,j)/Roor_node(i*(i+1)/2)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              ! Place Joh into the full size matrix
              call bch_full_size_matrix(RHOoh_node,tmp_RHOoh_node,nnode,
     & nnode_BCH,ntBCH,maxnhwdata,node_to_be_est_BCH)
              
              ! Insert value to the node next to the boundary node.
              call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,maxnhwdata,tmp_RHOoh_node)
              
              ! Printout
              VariableName='roh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOoh'//trim(adjustl(nstr))//'.dat')
                if(ntBCH==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,tmp_RHOoh_node(:,ndb+mm),timehdata(ndb+mm),
     &notime(i),61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,tmp_RHOoh_node(:,ndb+mm),timehdata,
     &maxnhwdaet,nob,i,notime(i),ntBCH,BCHt,61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry_3d(Nsourc(1),
     &              noloc(i),1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,tmax,ids,61)
                endif
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(aflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOah(i,j) = 
     &Rah(i,j)/Raar_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rah'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOah'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(nflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOnh(i,j) = 
     &Rnh(i,j)/Rnnr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rnh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOnh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(tsflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOtsh(i,j) = 
     &Rtsh(i,j)/Rtstsr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rtsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOtsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(trflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOtrh(i,j) = 
     &Rtrh(i,j)/Rtrtrr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rtrh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOtrh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          
          
      !! fft
      kk=0
      if(kk==1) then
      kk=1 ! Number of dominant frequencies
      ! Power of 2
      do k=1,30
          if(2**k<maxnhwdata .and. maxnhwdata<=2**(k+1)) then
              mm=2**(k+1) ! Data length
              exit
          endif
      enddo
      do n=1,2
        do i=1,nmat
          if(n==1) tmp_Jfh(:)=RHOfh(i,:)
          if(n==2) tmp_Jfh(:)=RHOsh(i,:)
          call fft(tmp_Jfh,maxnhwdata,1,Rffr_spec,maxnhwdata)
          !Rffr_fft(:,:,i)=Rffr_spec(:,:)
          
          !if(i==201) then
          !open(777,file='Jfh_201.dat')
          !do j=1,maxnhwdata
          !    write(777,'(3(2XF13.9))') (Rffr_spec(j,k),k=1,3)
          !enddo
          !close(777)
          !endif
          
          ! Calculate period
          if(i==1) then
              period=0
              do j=1,kk*2
                  k=j
                  if(Rffr_spec(1,1)==1) k=k+1
                  tmp=Rffr_spec(k,1)
                  if(tmp<=mm) period=period+mm*2/(tmp-1) ! Period
              enddo
              period=period/kk*(timehdata(2)-timehdata(1)) ! [T/cycle]
          endif
          
          ! Calculate amplitude and phase spectrums
          amp(i)=0
          phase(i)=0
          
          ! Avoid infinite frequency
          k=1
          do m=1,20
              if(Rffr_spec(k,1)<=3 .or. Rffr_spec(k,1)>=2*mm-3) then
                  k=k+1
              else
                  exit
              endif
          enddo
          do j=k,k-1+kk*2
              tmp=Rffr_spec(j,1)
              if(tmp<=mm) then
            ! Amplitude spectrum
            amp(i)=amp(i)+
     & sqrt(Rffr_spec(j,2)**2+Rffr_spec(j,3)**2)/(mm/2)
            
            ! Phase spectrum
            tmp=Rffr_spec(j,2)/sqrt(Rffr_spec(j,2)**2+Rffr_spec(j,3)**2)
            tmp=acos(tmp)
            
            ! Adjust to the correct quadrant
            !if(Rffr_spec(j,2)>=0 .and. Rffr_spec(j,3)>=0) then
            !    tmp=tmp ! The first quadrant
            !elseif(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)>=0) then
            !    tmp=tmp ! The second quadrant
            !elseif(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)<0) then
            if(Rffr_spec(j,2)<0 .and. Rffr_spec(j,3)<0) then
                tmp=2*3.1415926-tmp ! The third quadrant
            elseif(Rffr_spec(j,2)>=0 .and. Rffr_spec(j,3)<0) then
                tmp=2*3.1415926-tmp ! The fourth quadrant
            endif
            
            !! Adjust if should be more than 2pi
            !if(j>1) then
            !if(tmp+2<phase(i)/(j-1) .or. tmp>phase(i)/(j-1)+2) then
            !    tmp=tmp+2*3.1415926
            !endif
            !endif
            phase(i)=phase(i)+tmp
              endif
          enddo
          
          amp(i)=amp(i)/kk ! [L]
          phase(i)=phase(i)/kk ! [rad]
          TimeLag(i)=phase(i)/2/3.1415926*period ! [T]
        enddo
      
          ! Printout in tecplot form
      if(n==1) open(777,file='rfh_fft.dat')
      if(n==2) open(777,file='rsh_fft.dat')
      write(777,*) 'Title=""'
      
      ! 1D
    !  write(777,*) 'Variables="element.",',
    ! & '"Amplitude Spectrum","Phase Spectrum","Time Lag"'
    !  write(777,*) 'Zone T=""'
    !  do j=1,nmat
    !      write(777,'(I,4(1XF15.10))') j,amp(j),phase(j),TimeLag(j)
    !  enddo
      
      ! 2D
      write(777,'(A,A)') 
     &  'Variables="x","y",',
     & '"Amplitude Spectrum","Phase Spectrum","Time Lag"'
      write(777,
     &  '(A,3XI7,3XA4,3XI7,3XA)') 
     &  'zone T= "", n=',NNode,', e=',nmat,
     &  ', datapacking=block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
      
      do j=1,NNode
          write(777,*) X(j)
      enddo    
      do j=1,NNode
          write(777,*) Y(j)
      enddo
      do j=1,nmat
          write(777,*)amp(j)
      enddo
      do j=1,nmat
          write(777,*)phase(j)
      enddo
      do j=1,nmat
          write(777,*)TimeLag(j)
      enddo
      DO j=1,nmat
          WRITE(777,*) (NodMat(j,k),k = 1,4)
      ENDDO
         
      close(777)
      enddo
      endif
      
      return
      endsubroutine
!********************************************************************************!
!********************************************************************************! 
      subroutine writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh,
     &fortime,notime,FileID,VariableName)
      !================================================================================!
      ! Printout cokrig result. Yu-Li 2016.04.06                                       !
      !================================================================================!
      IMPLICIT NONE
	integer i,j,k,n,kct
      
      integer nmat
      INTEGER nnode,nelem,maxnhwdata,Nodmat(Nelem,9),notime
      integer FileID
      REAL*8 x(nnode),y(nnode),Jfh(nmat,notime)
      real*8 fortime(maxnhwdata)
      character*20 VariableName
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      
      call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      
!============
       do kct=1,notime
            if(kct==1) then
                write(FileID,'(A)') 'title="  "'           
                write(FileID,'(A,A,A)') 
     &  'Variables="x","y","',trim(adjustl(VariableName)),'"'
                write(FileID,
     &  '(A,3XF10.4,3XA,3XI,3XA,3XI,3XA,3XF10.4)') 
     &  'zone T= " time = ',fortime(kct),'" n=',NNodeMat,', e=',
     &  nmat,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered),solutiontime=',fortime(kct)
            else
                write(FileID,
     &  '(A,3XF10.4,3XA,3XI,3XA,3XI,3XA,3XF10.4)')
     &  'zone T= " time = ',fortime(kct),'" n=',NNodeMat,', e=',
     &  nmat,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1,
     & solutiontime=',fortime(kct)
	      endif
	       
         if(kct==1) then
           do n=1,NNodeMat
              write(FileID,*) X(material_node_number(n,1))
           enddo    
           do n=1,NNodeMat
              write(FileID,*) Y(material_node_number(n,1))
           enddo
         endif
         
         do n=1,nmat
              write(FileID,*)Jfh(n,kct)
         enddo     
         if(kct==1) then
             DO n = 1 , nmat
              WRITE (FileID,*) (NodMatMat_tecplot(n,k),k = 1,4)
             ENDDO
         endif
      enddo
      
      
	return
      !================================================================================!
      ! Printout cokrig result. Yu-Li 2016.04.06                                       !
      !================================================================================!
      endsubroutine writeres_element
      
      subroutine printRffr(Rffr,Filename,niter,nmat,isize,FileID)
      implicit none
      
      integer niter,nmat,FileID
      integer*8 isize
      real*8 Rffr(isize)
      character*3 Filename
      
      integer i,j,k,m,n
      integer n1,n2,n3,n4
      integer nmat2,nnode
      
      
      nnode=(nmat+1)*(nmat+1)
      nmat2=nmat*nmat
      
      !write(nstr,*) niter
      !OPEN (9473,FILE = "Rffr"//trim(adjustl(nstr))//".dat")
      if(niter==1) then
      !OPEN (FileID,FILE = "Rffr.dat")
      OPEN (FileID,FILE = trim(adjustl(Filename))//".dat")
      write(FileID,'(A)') 'title="  "'           
      write(FileID,'(A,A,A)') 'Variables="x","y","',Filename,'"'
      write(FileID,
     &  '(A,1XI,1XA,1XI,1XA,1XI,1XA,1XI)') 
     &  'zone T= " time = ',niter,'" n=',nnode,', e=',
     &  nmat2,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered),solutiontime=',niter
      else
      write(FileID,
     &  '(A,1XI,1XA,1XI,1XA,1XI,1XA,1XI)')
     &  'zone T= " time = ',niter,'" n=',nnode,', e=',
     &  nmat2,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1,
     & solutiontime=',niter
      endif
	       
      if(niter==1) then
          do j=1,nmat+1
              do n=1,nmat+1
                  write(FileID,*) n
              enddo
          enddo    
          do j=1,nmat+1
              do n=1,nmat+1
                  write(FileID,*) j
              enddo
          enddo    
      endif
         
      do j=1,nmat
          do n=1,nmat
              if (n.le.j) then
                  write(FileID,*) Rffr(j*(j-1)/2+n) !Jfh*Rffr, Rffr: left diagnoal term
              else
                  write(FileID,*) Rffr(n*(n-1)/2+j) !Jfh*Rffr, Rffr: right diagnoal term
              endif
          enddo
      enddo
      
      if(niter==1) then
        do j=1,nmat
          do n=1,nmat
              n1=(j-1)*(nmat+1)+n
              n2=n1+1
              n3=n2+nmat+1
              n4=n1+nmat+1
              
              WRITE (FileID,*) n1,n2,n3,n4
          enddo
        enddo
      endif
      
      !close(9473)
      return
      endsubroutine
      
      subroutine printRhh(niter,Rhh,nmat,FileID)
      implicit none
      
      integer niter,nmat,FileID
      real*8 Rhh(nmat,nmat)
      
      integer i,j,k,m,n
      integer n1,n2,n3,n4
      integer nmat2,nnode
      
      
      nnode=(nmat+1)*(nmat+1)
      nmat2=nmat*nmat
      
      !write(nstr,*) niter
      !OPEN (9473,FILE = "Rffr"//trim(adjustl(nstr))//".dat")
      if(niter==2) then
      OPEN (FileID,FILE = "Rhh.dat")
      write(FileID,'(A)') 'title="  "'           
      write(FileID,'(A,A,A)') 'Variables="x","y","Rhh"'
      write(FileID,
     &  '(A,1XI,1XA,1XI,1XA,1XI,1XA,1XI)') 
     &  'zone T= " time = ',niter,'" n=',nnode,', e=',
     &  nmat2,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered),solutiontime=',niter
      else
      write(FileID,
     &  '(A,1XI,1XA,1XI,1XA,1XI,1XA,1XI)')
     &  'zone T= " time = ',niter,'" n=',nnode,', e=',
     &  nmat2,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1,
     & solutiontime=',niter
      endif
	       
      if(niter==2) then
          do j=1,nmat+1
              do n=1,nmat+1
                  write(FileID,*) n
              enddo
          enddo    
          do j=1,nmat+1
              do n=1,nmat+1
                  write(FileID,*) j
              enddo
          enddo   
      endif
         
      do j=1,nmat
          do n=1,nmat
              write(FileID,*) Rhh(n,j)
          enddo
      enddo
      
      if(niter==2) then
        do j=1,nmat
          do n=1,nmat
              n1=(j-1)*(nmat+1)+n
              n2=n1+1
              n3=n2+nmat+1
              n4=n1+nmat+1
              
              WRITE (FileID,*) n1,n2,n3,n4
          enddo
        enddo
      endif
      
      !close(9473)
      return
      endsubroutine
      
      subroutine PrintoutCov3(NODMAT,X,Y,
     * IDS,MXPRNT,NELEM,NNODE,nts,hdata,iout,
     * lhdata,tmax,
     * maxnhwdata,timeHdata,  !moment variables
     * fortime,nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
     & Nsourc,Nelsrc,max_nsourc,max_nhead,nctimes,
     & nmat,   !arguments related to zone are added by Rubin 
     & NNodeMat,NodMatMat,
     * MatCenter,Rhh, !20151113
     & pflag,Rph_node,ntpump,pumpt,ctp,
     & pumptCenter,nnode_pump,node_to_be_est_pump,
     & Rppr_node,Rppr_size,
     & bchflag,Roh_node,ntBCH,BCHt,ctBCH,
     & BCHtCenter,nnode_BCH,node_to_be_est_BCH,
     & Roor_node,Roor_size,
     & kct,ndb,kode,
     & nkl,Covoption,niter,
     & fflag,Hfh,gf,lamdaf,Rffr_dia,Jfh,Rfh,
     & sflag,Hsh,gs,lamdas,Rssr_dia,Jsh,Rsh,
     & aflag,Hah,ga,lamdaa,Raar_dia,Jah,Rah,
     & nflag,Hnh,gn,lamdan,Rnnr_dia,Jnh,Rnh,
     & tsflag,Htsh,gts,lamdats,Rtstsr_dia,Jtsh,Rtsh,
     & trflag,Htrh,gtr,lamdatr,Rtrtrr_dia,Jtrh,Rtrh,
     & Hph,gp,lamdap,Rppr_dia,
     & nprocs,myrank)
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnd,maxnhwdata,nnode,nelem,nts
	integer nus,Nodmat(Nelem,9),iout
      integer i,j,k,kk,m,n
	integer IDS,MXPRNT
	real*8 X(NNODE),Y(NNODE)
	real*8 tmax

      parameter(maxnd=20000)
      
      real*8 hdata(maxnhwdata,2)
      integer lhdata(maxnhwdata)
	real*8 fortime(nts)

      integer nn
      integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499),maxnhwdaet   !yu-li changes from 100 to current number. Should be larger than "numtim". 

	real*8 timeHdata(maxnhwdata)
      
      real*8 Rfh(nmat,maxnhwdata),Rsh(nmat,maxnhwdata)            !zonation method is added into CovMatrix1 fuction
      real*8 Rah(nmat,maxnhwdata),Rnh(nmat,maxnhwdata)
      real*8 Rtsh(nmat,maxnhwdata),Rtrh(nmat,maxnhwdata)
      
      integer nmat,MatGridNum                   !nmat is the new variables for defining zonation 
      real*8 MatCenter(Nmat,4),Rhh(maxnhwdata,maxnhwdata)
      Integer NNodeMat,NodMatMat(nmat,9)
      
      real*8 time_start,time_end
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat),Rppr_dia(nmat)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      character*20 nstr,nstr2
      integer ntpump
      real*8 pumpt(maxnd),pumptCenter(maxnd),ctp
      integer mm,mmm
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer Nsourc(nctimes)
	Integer Nelsrc(nctimes,max_nsourc),tmp_Nelsrc(1,max_nsourc)
      Integer max_nsourc,max_nhead,nctimes,kct,ndb
      character*20 VariableName
      
      ! Correlation Coefficient
      real*8 RHOfh(nmat,maxnhwdata)
      real*8 RHOsh(nmat,maxnhwdata)
      real*8 RHOph_node(nnode*ntpump,maxnhwdata)
      real*8 RHOoh_node(nnode*ntBCH,maxnhwdata)
      real*8 RHOah(nmat,maxnhwdata)
      real*8 RHOnh(nmat,maxnhwdata)
      real*8 RHOtsh(nmat,maxnhwdata)
      real*8 RHOtrh(nmat,maxnhwdata)
      
      ! Sensitivity
      real*8 Jfh(nmat,maxnhwdata)
      real*8 Jsh(nmat,maxnhwdata)
      real*8 Jph_node(nnode*ntpump,maxnhwdata)
      real*8 Joh_node(nnode*ntBCH,maxnhwdata)
      real*8 Jah(nmat,maxnhwdata)
      real*8 Jnh(nmat,maxnhwdata)
      real*8 Jtsh(nmat,maxnhwdata)
      real*8 Jtrh(nmat,maxnhwdata)
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag,modelBCH,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 Roh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer*8 Roor_size
      real*8 Roor_node(Roor_size)
      integer ntBCH
      real*8 BCHt(maxnd),BCHtCenter(maxnd),ctBCH
      ! Estimate boundary head yuli 2017.10.16
      
      real*8 tmp_Rph_node(nnode*ntpump,maxnhwdata)
      real*8 tmp_RHOph_node(nnode*ntpump,maxnhwdata)
      integer kode(nnode)
      real*8 tmp_Roh_node(nnode*ntBCH,maxnhwdata)
      real*8 tmp_RHOoh_node(nnode*ntBCH,maxnhwdata)
      
      CHARACTER*128 string
      
      ! fft
      real*8 Rffr_fft(maxnhwdata,3,nmat),Rffr_spec(maxnhwdata,3),
     & tmp_Jfh(maxnhwdata),period,amp(nmat),phase(nmat),TimeLag(nmat),
     & tmp
      
      ! KLE
      integer nkl
      real*8 Hfh(maxnhwdata,nkl),gf(nmat,nkl),lamdaf(nkl)
      real*8 Hsh(maxnhwdata,nkl),gs(nmat,nkl),lamdas(nkl)
      real*8 Hah(maxnhwdata,nkl),ga(nmat,nkl),lamdaa(nkl)
      real*8 Hnh(maxnhwdata,nkl),gn(nmat,nkl),lamdan(nkl)
      real*8 Htsh(maxnhwdata,nkl),gts(nmat,nkl),lamdats(nkl)
      real*8 Htrh(maxnhwdata,nkl),gtr(nmat,nkl),lamdatr(nkl)
      real*8 Hph(maxnhwdata,nkl),gp(nmat,nkl),lamdap(nkl)
      
      ! Rffr option
      integer Covoption
      
      integer niter
      
      
      if(Covoption==1) then
      ! Convert to sensivity
      if(fflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hfh,Jfh,gf,lamdaf,nprocs,myrank)
      if(sflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hsh,Jsh,gs,lamdas,nprocs,myrank)
      if(aflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hah,Jah,ga,lamdaa,nprocs,myrank)
      if(nflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Hnh,Jnh,gn,lamdan,nprocs,myrank)
      if(tsflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Htsh,Jtsh,gts,lamdats,nprocs,myrank)
      if(trflag==1) call HtoJ(nkl,maxnhwdata,nmat,
     & Htrh,Jtrh,gtr,lamdatr,nprocs,myrank)
      
      ! Convert to covariance
      if(fflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hfh,Rfh,gf,lamdaf,nprocs,myrank)
      if(sflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hsh,Rsh,gs,lamdas,nprocs,myrank)
      if(aflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hah,Rah,ga,lamdaa,nprocs,myrank)
      if(nflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Hnh,Rnh,gn,lamdan,nprocs,myrank)
      if(tsflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Htsh,Rtsh,gts,lamdats,nprocs,myrank)
      if(trflag==1) call HtoR(nkl,maxnhwdata,nmat,
     & Htrh,Rtrh,gtr,lamdatr,nprocs,myrank)
      
    !  open(777,file='Jfh_pert.dat')
    !  do i=1,nmat
    !      write(777,'(<maxnhwdata>(2XF19.13))') 
    ! & (Jfh(i,k),k=1,maxnhwdata)
    !  enddo
    !  close(777)
      
      ! Rhh
      call calculate_HH(Rhh,maxnhwdata,nkl,
     & fflag,sflag,aflag,nflag,pflag,tsflag,trflag,
     & Hfh,Hsh,Hah,Hnh,Hph,Htsh,Htrh,
     & nprocs,myrank)
      
      elseif(Covoption==2) then
          
      endif
      
      if(myrank/=0) return
      
            ! Printout Jfh
            if(fflag==1) then
              VariableName='Jfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                write(nstr2,*) niter
                open(unit=61,file=
     & 'Jfh'//trim(adjustl(nstr))//'-'//trim(adjustl(nstr2))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rsh
            if(sflag==1) then
              VariableName='Jsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                write(nstr2,*) niter
                open(unit=61,file=
     & 'Jsh'//trim(adjustl(nstr))//'-'//trim(adjustl(nstr2))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            
            ! Printout Rfh
            if(fflag==1) then
              VariableName='Rfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rfh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Rsh
            if(sflag==1) then
              VariableName='Rsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
      
        ! Printout RHOfh Correlation Coefficient
          if(fflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOfh(i,j) = 
     &Rfh(i,j)/Rffr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rfh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOfh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          if(sflag==1) then
              do j=1, maxnhwdata
	          do i=1,nmat
	            RHOsh(i,j) = 
     &Rsh(i,j)/Rssr_dia(i)**0.5/Rhh(j,j)**0.5
	          enddo
              enddo
              
              VariableName='rsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='RHOsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element(x,y,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
      
      return
      endsubroutine
      