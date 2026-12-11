
C***********************************************************************
C-- this subroutine prints out the results at desired time steps
C***********************************************************************
 
      SUBROUTINE OUTPUT_3D(C,Kp,Nb,Nc,Nn,No,Np,P,Q,Q1,Q2,Q3,T,X,Y,z,
     & Iprint,Nelem,Time,Nodmat,kfltyp,nout,timep,p1)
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

      REAL*8 C,P,Q,Q1,Q2,Q3(Nn),T,Time,X,Y,timep,p1(Nn),z(Nn)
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
    !      WRITE (2,'(a)') 'variables = "x","y","z","p","H",
    ! &"moisture","fluxx","fluxy","fluxz","conc."'
          !IF ( Nc==1 ) WRITE (2,'(a)') 'variables = "x","y","z","p","H"'
          IF ( Nc==1 ) WRITE (2,'(a)') 'variables = "x","y","z","p","H",
     & "n","q1","q2","q3","c"'
          IF ( Nc/=1 ) WRITE (2,'(a)') 'variables = "x","y","z","p","H",
     & "n","q1","q2","q3","c"'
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
            DO i = 1 , Nn
            WRITE (2,99001) X(i),Y(i),z(i),P(i),p(i)+z(i),T(i),
     & Q1(i),Q2(i),Q3(i),0.0
    !        WRITE (2,99001) X(i),Y(i),z(i),P(i),p(i)+z(i)
            ENDDO
        else
            DO i = 1 , Nn
              WRITE (2,99001) P(i),p(i)+z(i),T(i),
     & Q1(i),Q2(i),Q3(i),0.0
    !          WRITE (2,99001) P(i),p(i)+z(i)
            ENDDO
        endif
      ELSE
C----------------------end of modification by Yeh-------------------
  !      if(Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) then   !JSC, quote this line
        IF ( Iprint==0 ) THEN
	      DO i = 1 , Nn
                WRITE (2,99001) X(i),Y(i),z(i),P(i),p(i)+z(i),T(i),
     & Q1(i),Q2(i),Q3(i),C(i)
            ENDDO
        else
	      DO i = 1 , Nn
                WRITE (2,99001) P(i),p(i)+z(i),T(i),
     & Q1(i),Q2(i),Q3(i),C(i)
            ENDDO
        endif
      ENDIF
 
      RETURN
99001 FORMAT (10E15.6E3)
 1101 FORMAT (////,'0',6('  NODE   PRESS HEAD  '),//)
 1108 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle')
 1110 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle,
     &     varsharelist = ([1-2]=1), connectivitysharezone = 1')
 1109 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=brick')
 1111 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=brick,
     &     varsharelist = ([1-3]=1), connectivitysharezone = 1')
 1112 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=brick,solutiontime=',E14.6)
 1113 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=brick,
     &     varsharelist = ([1-3]=1), connectivitysharezone = 1,
     &     solutiontime=',E14.6)

 1102 FORMAT (6(I6,E14.5,2X))
 1103 FORMAT (///,' DISCHARGE VALUES AT BOUNDARY NODES --',///,
     &        6('  NODE    DISCHARGE  '),/)
 1104 FORMAT (6(I6,E15.5,1X))
 1105 FORMAT (////,'0',4('  NODE   PRESS HEAD   CONCNTRTN  '),//)
 1106 FORMAT (4(I6,2E14.5))
 1107 FORMAT (////,'0',6('  NODE   CONCNTRTN   '),//)
      END SUBROUTINE
       
      subroutine Printout_Est_Field_3D(x,y,z,nodmat,
     * nelem,nnode,nmat,NNodeMat,NodMatMat,niter,restart_niter,
     * HomoFlag,oldnmat,isize,
     * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,nflag,Rnnr_dia,
     * tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
      
      use material
      implicit none
      
      integer nelem,nnode,nmat,NNodeMat
      integer Nodmat(Nelem,9),NodMatMat(nmat,9)
      real*8 x(nnode),y(nnode),z(nnode)
      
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
     &  'Variables="x","y","z","Pert. ln(K)","Var. ln(K)","K"'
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
             n=nodmat(i,9)
             Rffr_dia2(i)=Rffr_dia(n)
         enddo
        
         call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & oldnmat,nnode,NodMatMat,niter,restart_niter,61,HomoFlag,
     & tmp_SATK2(:,1),Rffr_dia2)
         close(61)
         
    !     open(unit=61,file='O-Rffr.dat',ACCESS='APPEND')
    !     call writeres_zone3(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    ! & Rffr,isize)
    !     close(61)
         
      endif
      
    !  ! Diffusivity
    !  if(fflag==1) then
    !    if(niter==1) then
    !      open(unit=61,file='O-destimate.dat',STATUS = 'unknown')
    !      write(61,'(A)') 'title="  "'           
    !      write(61,'(A)') 
    ! &  'Variables="x","y","z","Pert. ln(D)","Var. ln(D)","D"'
    !    else
    !      open(unit=61,file='O-destimate.dat',ACCESS='APPEND')
    !    endif
    !    
    !    ! Material element.
    !    tmp_SATK = transpose(SATK_MatGrid(:,:)) ! To avoid warning message.
    !    do n=1,nmat
    !      tmp_SATK(n,1)=tmp_SATK(n,1)/SS_MatGrid(n)
    !      !tmp_SATK(n,2)=tmp_SATK(n,2)/SS_MatGrid(n)
    !    !!! How to calculate Rddr from Rffr and Rssr? yu-li 2017.06.13
    !      tmp_SATK(n,2)=0
    !    enddo
    !    
    !     call writeres_zone2(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    !! & tmp_SATK(:,1),Rffr_dia)
    ! & tmp_SATK(:,1),tmp_SATK(:,2))
    !     
    !     close(61)
    !  endif
      
      if(sflag==1) then
        if(niter==1) then
          open(unit=61,file='O-sestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","z","Pert. ln(Ss)","Var. ln(Ss)","Ss"'
        else
          open(unit=61,file='O-sestimate.dat',ACCESS='APPEND')
        endif
        
        ! Material element.
    !     call writeres_zone2(x,y,nodmat,nelem,nnode,
    ! & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
    ! & SS_MatGrid,Rssr_dia)
         
         ! Computational element.
         do i=1,nelem
             n=nodmat(i,9)
             Rffr_dia2(i)=Rssr_dia(n)
         enddo
         
         call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & SS,Rffr_dia2)
         close(61)
      endif
      if(aflag==1) then
        if(niter==1) then
          open(unit=61,file='O-aestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","z","Pert. ln(a)","Var. ln(a)","a"'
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
     &  'Variables="x","y","z","Pert. ln(n)","Var. ln(n)","n"'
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
     &  'Variables="x","y","z","Pert. ln(ts)","Var. ln(ts)","ts"'
        else
          open(unit=61,file='O-tsestimate.dat',ACCESS='APPEND')
        endif
        
         ! Computational element.
         do i=1,nelem
             n=nodmat(i,9)
             Rffr_dia2(i)=Rtstsr_dia(n)
         enddo
         
         call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & WCS,Rffr_dia2)
         close(61)
      endif
      if(trflag==1) then
        if(niter==1) then
          open(unit=61,file='O-trestimate.dat',STATUS = 'unknown')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
     &  'Variables="x","y","z","Pert. ln(tr)","Var. ln(tr)","tr"'
        else
          open(unit=61,file='O-trestimate.dat',ACCESS='APPEND')
        endif
        
         ! Computational element.
         do i=1,nelem
             n=nodmat(i,9)
             Rffr_dia2(i)=Rtrtrr_dia(n)
         enddo
         
         call writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     & oldnmat,NNodeMat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & WCR,Rffr_dia2)
         close(61)
      endif
      
      
      return
      endsubroutine
!********************************************************************************!
!********************************************************************************! 
      ! Printout estimated field based on computational element.
      subroutine writeres_zone4_3D(x,y,z,nodmat,nelem,nnode,
     * nmat,NNodeMat,NodMatMat,niter,restart_niter,FileID,HomoFlag,
     * Estf,Rffr_dia)
      
      IMPLICIT NONE
	integer i,j,k,n,nelem,nnode,FileID,HomoFlag,nus
	
      integer Nodmat(Nelem,9)
      real*8 x(nnode),y(nnode),z(nnode)
	
	integer niter
	real*8 sum,average,tmp ! yu-li corrected for distributed initial guess 2015.11.16
      
      integer nmat
      integer*8 isize
      real*8 Rffr_dia(nmat)
	real*8 Estf(nelem)
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,8)
      
      ! Restart
      integer restart_niter
      
      
    !  call Convert_MaterialGrid_nodal_element_to_tecplot_format(
    ! & nodmatmat,nmat,nnode,NNodeMat,
    ! & material_node_number,NodMatMat_tecplot)
      if(nmat==nelem) then
          NNodeMat=nnode
          do i=1,nnode
              material_node_number(i,1)=i
          enddo
          NodMatMat_tecplot(:,:)=NodMatMat(:,1:8)
      else
          !!! Not sure whether this is good for 3-D.
          !!! Not sure whether this is good for all kind of mesh (e.g., Tetrahedron) and mixed mesh.
          call Convert_MaterialGrid_nodal_element_to_tecplot_format_3D(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      endif
      
      if(niter==1) then
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',nnode,', e=',
     &  nelem,', datapacking=
     &  block,zonetype=febrick,
     &  varlocation=([4-6]=cellcentered)'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',nnode,', e=',
     &  nelem,' , datapacking=
     &  block,zonetype=febrick,
     &  varlocation=([4-6]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-3]=1), connectivitysharezone = 1'
      endif
      
      if(niter==1) then
        do n=1,nnode
          write(FileID,*) X(n)
        enddo    
        do n=1,nnode
          write(FileID,*) Y(n)
        enddo 
        do n=1,nnode
          write(FileID,*) z(n)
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
              k=nodmat(n,9)
              write(FileID,*) Rffr_dia(k)
          enddo
          do n=1,nelem
              write(FileID,*) Estf(n)
          enddo 
      else ! Effective field (assume to be homogeneous)
          sum = 0
          do n=1,nelem
               !k=NodMatMat(nodmat(n,9),5)
               !tmp=log(Estf(k))-0.5*Rffr(k*(k+1)/2)
               tmp=log(Estf(n))
               sum = sum + tmp
          enddo
          average = sum / nelem
          
          do n=1,nelem
              !k=NodMatMat(nodmat(n,9),5)
              !tmp=log(Estf(k))-0.5*Rffr(k*(k+1)/2)
              tmp=log(Estf(n))
              write(FileID,*) tmp - average
          enddo
          do n=1,nelem
              k=nodmat(n,9)
              write(FileID,*) Rffr_dia(k)
          enddo
          do n=1,nelem
              !k=NodMatMat(nodmat(n,9),5)
              write(FileID,*) Estf(n)
          enddo 
      endif
      
      if(niter==1) then
          !DO n = 1 , nelem
          ! WRITE (FileID,*) (NodMat(n,k),k = 1,8)
          !ENDDO
          do n=1,nelem
              nus=8
              IF(NODMAT(N,7).EQ.NODMAT(N,6)) NUS=6
              IF(NODMAT(N,5).EQ.NODMAT(N,4)) NUS=4
              if(nus==8) then
                  WRITE (FileID,'(8(1xi7))') (Nodmat(n,k),k = 1,8)
              elseif(nus==6) then
                  WRITE (FileID,'(8(1xi7))') 
     & Nodmat(n,1),Nodmat(n,2),Nodmat(n,3),Nodmat(n,3),
     & Nodmat(n,4),Nodmat(n,5),Nodmat(n,6),Nodmat(n,6)
              elseif(nus==4) then
                  WRITE (FileID,'(8(1xi7))') 
     & Nodmat(n,1),Nodmat(n,2),Nodmat(n,3),Nodmat(n,3),
     & Nodmat(n,4),Nodmat(n,4),Nodmat(n,4),Nodmat(n,4)
              endif
          enddo
      endif     
      
      
	return
	endsubroutine
      subroutine mat_tecplot_3D(NNodeMat,nmat,NodMat,nelem,
     &NodMatMat,x,y,z,nnode)
      !================================================================================!
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      !================================================================================! 
      use material
      IMPLICIT NONE

      real*8 x(nnode),y(nnode),z(nnode),fz
	Integer NNodeMat,nmat,NodMatMat(nmat,9)
	Integer nnode,nelem,Nodmat(Nelem,9)
	
	Integer n,k,j,i
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,8)
      integer nus

      if(nmat==nelem) then
          NNodeMat=nnode
          do i=1,nnode
              material_node_number(i,1)=i
          enddo
          NodMatMat_tecplot(:,:)=NodMatMat(:,1:8)
      else
          !!! Not sure whether this is good for 3-D.
          !!! Not sure whether this is good for all kind of mesh (e.g., Tetrahedron) and mixed mesh.
          call Convert_MaterialGrid_nodal_element_to_tecplot_format_3D(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      endif
      
	open(90,file='O-material_tecplot.dat')
      
      write(90,'(A)') 'title="  "'           
      write(90,'(A)') 
     &  'Variables="x","y","z",
     &"Kx","Ky","Kz","n","Ss",
     &"alphax","betax","alphay","betay",
     &"alpham","betam","thetas","thetar",
     &"Dlong","Dt","Dm","rhob"'
      write(90,'(A,3XI7,3XA4,3XI7,3XA)') 
     &  'zone T= "Material Field" n=',NNodeMat,', e=',
     &nmat,', datapacking=
     &block,zonetype=febrick,
     &varlocation=([4-20]=cellcentered)'
      
      j=2000    ! To avoid the problem that when data are too long, tecplot can't load into itself.
      do n=1,NNodeMat
        write(90,'(1XF12.4)',advance='no') X(material_node_number(n,1))
        if(MOD(n,j)==0) write(90,*)
      enddo 
      write(90,*)    
      do n=1,NNodeMat
        write(90,'(1XF12.4)',advance='no') Y(material_node_number(n,1))
        if(MOD(n,j)==0) write(90,*)
      enddo 
      write(90,*)   
      do n=1,NNodeMat
        write(90,'(1XF12.4)',advance='no') z(material_node_number(n,1))
        if(MOD(n,j)==0) write(90,*)
      enddo 
      write(90,*)  
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')SATK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')SATK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')SATK_MatGrid(3,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XF6.3)',advance='no')POR_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')SS_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')ALPHAK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')BETAK_MatGrid(1,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')ALPHAK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')BETAK_MatGrid(2,n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(3XE10.3)',advance='no')ALPHAT_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')BETAT_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XF6.3)',advance='no')WCS_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XF6.3)',advance='no')WCR_MatGrid(n)
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')fz(DLONG_MatGrid(n))
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')fz(DTR_MatGrid(n))
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')fz(DMOL_MatGrid(n))
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      do n=1,nmat
          write(90,'(1XE10.3)',advance='no')fz(BULKD_MatGrid(n))
          if(MOD(n,j)==0) write(90,*)
      enddo
      write(90,*)
      
      !DO n = 1 , nmat
      !    WRITE (90,*) (NodMatMat_tecplot(n,k),k = 1,8)
      !ENDDO
          do n=1,nmat
              nus=8
              IF(NodMatMat_tecplot(N,7).EQ.NodMatMat_tecplot(N,6)) NUS=6
              IF(NodMatMat_tecplot(N,5).EQ.NodMatMat_tecplot(N,4)) NUS=4
              if(nus==8) then
                  WRITE (90,'(8(1xi7))') 
     & (NodMatMat_tecplot(n,k),k = 1,8)
              elseif(nus==6) then
                  WRITE (90,'(8(1xi7))') 
     & NodMatMat_tecplot(n,1),NodMatMat_tecplot(n,2),
     & NodMatMat_tecplot(n,3),NodMatMat_tecplot(n,3),
     & NodMatMat_tecplot(n,4),NodMatMat_tecplot(n,5),
     & NodMatMat_tecplot(n,6),NodMatMat_tecplot(n,6)
              elseif(nus==4) then
                  WRITE (90,'(8(1xi7))') 
     & NodMatMat_tecplot(n,1),NodMatMat_tecplot(n,2),
     & NodMatMat_tecplot(n,3),NodMatMat_tecplot(n,3),
     & NodMatMat_tecplot(n,4),NodMatMat_tecplot(n,4),
     & NodMatMat_tecplot(n,4),NodMatMat_tecplot(n,4)
              endif
          enddo
      
      !close(90)
      
      return
      !================================================================================!
      ! Write material.dat into tecplot format ! Added by yu-li 2015.09.28
      !================================================================================! 
      end subroutine
!********************************************************************************!
!********************************************************************************! 
      ! Convert material grid nodal element relationship to tecplot format
      subroutine 
     & Convert_MaterialGrid_nodal_element_to_tecplot_format_3D(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      implicit none
      
      integer i,j,k,n
      integer nnode,nmat,NNodeMat,NodMatMat(nmat,9)
      
	Integer repeat,minNodMatMat,base,temp
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,8)
      
      
      ! Calculate number of material grid node NNodeMat.
      i=1
      material_node_number(i,1) = nodmatmat(1,1)
      i=i+1
      repeat = 0
      do n=1,nmat
        do j=1,8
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
            if(i>1) i = i - 1
            goto 1
        else
            i = i + 1
            goto 1
        endif
      endif
      
      ! Reorder the node number of material grid for tecplot printout
      NodMatMat_tecplot(1:nmat,1:8) = NodMatMat(1:nmat,1:8)
      base = maxval(NodMatMat_tecplot(1:nmat,1:8)) + 10
      do i=1,NNodeMat
          minNodMatMat = minval(NodMatMat_tecplot(1:nmat,1:8))
          DO n = 1 , nmat
            do k=1,8
              if(NodMatMat(n,k)==minNodMatMat) then
                NodMatMat_tecplot(n,k) = base
              endif 
            enddo
          ENDDO
          base = base + 1
      enddo
      base = minval(NodMatMat_tecplot(1:nmat,1:8))
      DO n = 1 , nmat
        do k=1,8
          NodMatMat_tecplot(n,k) = NodMatMat_tecplot(n,k) - base + 1
        enddo
      ENDDO
      
      return
      endsubroutine
!********************************************************************************!
!********************************************************************************! 
      
      subroutine well_tecplot_geometry_3d2(Nsourc,Nodhead,Nhead,
     &              max_nsourc,x,y,z,Nnode,max_nhead,
     &              TomoNcelsrc,nctimes,ids,FileID)
      IMPLICIT NONE
        
      real*8 x(nnode),y(nnode),z(nnode)
	Integer Nsourc(nctimes),Nodhead(nnode),Nhead,Nnode,max_nhead
	Integer max_nsourc,TomoNcelsrc(nctimes,max_nsourc),nctimes,ids,FileID
	  
	Integer i,j,k,m,n
	Integer AlreadyPrintOutFlag
	Integer AlreadyPrintOutWell(nctimes*max_nsourc+1)
      real*8 deltaD,thick
	
      
      ! Caculate dz of the bottom layer
      deltaD=z(1)
      do i=1,nnode
          if(z(i)>deltaD) then
              deltaD=z(i)
              exit
          endif
      enddo
      deltaD=deltaD-z(1)
      
      ! Calculate domain thickness
      thick=z(nnode)-z(1)
      
      ! Observation well ! Obv wells are those in obwell.dat. 
      if(max_nhead > 0) then
          do n=1,Nhead
              i=Nodhead(n)
                    
              ! Well
              write(FileID,*) 
     &'GEOMETRY T=line3D C=cust42 CS=GRID3D LT=0.4'
              write(FileID,*) '1'
              write(FileID,*) '2'
              write(FileID,*) x(i),y(i),z(1)-0.5*thick
              write(FileID,*) x(i),y(i),z(nnode)+0.5*thick
                    
              ! Screen Inverval
              write(FileID,*) 
     &'GEOMETRY T=line3D C=black CS=GRID3D LT=0.8 FC=black'
              write(FileID,*) '1'
              write(FileID,*) '2'
              write(FileID,*) x(i),y(i),z(i)-deltaD
              write(FileID,*) x(i),y(i),z(i)+deltaD
          enddo  
      endif 
      
      ! Pumping well
      if(ids .eq. 1) then
          k=1
          AlreadyPrintOutWell=-1
          AlreadyPrintOutFlag=0
          do j=1,nctimes
              do n=1,Nsourc(j)
                 do i=1,k
                   if(TomoNcelsrc(j,n)==AlreadyPrintOutWell(i)) then
                      AlreadyPrintOutFlag=1
                      exit
                   endif
                 enddo
                 if(AlreadyPrintOutFlag==0) then
                    AlreadyPrintOutWell(k) = TomoNcelsrc(j,n)
                    k=k+1
                    
                    i=TomoNcelsrc(j,n)
                    
                    ! Well
                    write(FileID,*) 
     &'GEOMETRY T=line3D C=cust23 CS=GRID3D LT=0.4'
                    write(FileID,*) '1'
                    write(FileID,*) '2'
                    write(FileID,*) x(i),y(i),z(1)-0.5*thick
                    write(FileID,*) x(i),y(i),z(nnode)+0.5*thick
                    
                    ! Screen Inverval
                    write(FileID,*) 
     &'GEOMETRY T=line3D C=red CS=GRID3D LT=0.8 FC=red'
                    write(FileID,*) '1'
                    write(FileID,*) '2'
                    write(FileID,*) x(i),y(i),z(i)-deltaD
                    write(FileID,*) x(i),y(i),z(i)+deltaD
                 endif
                 AlreadyPrintOutFlag=0
              enddo 
          enddo
      endif
      
      
      return
      endsubroutine
      
      subroutine well_tecplot_name(Nsourc,Nodhead,
     & NodheadName,Nhead,max_nsourc,x,y,z,Nnode,
     & idhead,TomoNcelsrc,nctimes,mponly,ids)
      IMPLICIT NONE
        
      real*8 x(Nnode),y(Nnode),z(Nnode)
	Integer Nsourc(nctimes),Nodhead(Nhead),
     & Nhead,Nnode,idhead
	Integer max_nsourc,TomoNcelsrc(nctimes,max_nsourc),mponly,
     & nctimes,ids
      character*20 NodheadName(Nhead)
	  
	Integer n,i,j,k
	Integer AlreadyPrintOutFlag
	Integer AlreadyPrintOutWell(nctimes*max_nsourc+1)
      real*8 thick
      
      
      ! Calculate domain thickness
      thick=z(nnode)-z(1)
      
	open(90,file='O-well name.dat')
      
      ! Pumping well
      if(ids .eq. 1) then
          k=1
          AlreadyPrintOutWell=-1
          AlreadyPrintOutFlag=0
          do j=1,nctimes
              do n=1,Nsourc(j)
                 do i=1,k
                   if(TomoNcelsrc(j,n)==AlreadyPrintOutWell(i)) then
                      AlreadyPrintOutFlag=1
                      exit
                   endif
                 enddo
                 if(AlreadyPrintOutFlag==0) then
                    AlreadyPrintOutWell(k) = TomoNcelsrc(j,n)
                    k=k+1
                    
                    i=TomoNcelsrc(j,n)
                    
                    ! Need to change to pumping well name
    !                write(90,'(A,1XF14.4,A,1XF14.4A,1XF14.4,A)') 
    ! & 'TEXT CS=GRID3D,X=',x(i),',Y=',y(i),
    ! & ',Z=,',z(nnode)+0.75*thick,',C=black, H=2'
    !          write(90,'(A,A,A)') 
    ! & 'T="',trim(adjustl(NodheadName(n))),'"'
                 endif
                 AlreadyPrintOutFlag=0
              enddo 
          enddo
      endif
      
      ! Observation well
      if(idhead == 1) then
          do n=1,Nhead
              i=Nodhead(n)
              write(90,'(A,1XF14.4,A,1XF14.4A,1XF14.4,A)') 
     & 'TEXT CS=GRID3D,X=',x(i),',Y=',y(i),
     & ',Z=,',z(nnode)+0.75*thick,',C=black, H=2'
              write(90,'(A,A,A)') 
     & 'T="',trim(adjustl(NodheadName(n))),'"'
          enddo  
      endif 

      close(90)
      
      return
      endsubroutine
      !Print out Rfh, rhofh
      subroutine PrintoutCov_3D(NODMAT,X,Y,z,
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
      use sle_dims
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
	integer maxnhwdata,nnode,nelem,nts
	integer nus,nodmat(nelem,5),iout
      integer i,j,k,kk,m,n
	integer IDS,MXPRNT
	real*8 X(NNODE),Y(NNODE),z(NNODE)
	real*8 tmax

      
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
      real*8 MatCenter(nmat,3),Rhh(maxnhwdata,maxnhwdata)
      Integer NNodeMat,NodMatMat(nmat,5)
      
      real*8 time_start,time_end
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat),Rppr_dia(nmat)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag,modelp,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 Rph_node(nnode_pump*ntpump,maxnhwdata)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      CHARACTER*64 nstr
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Jsh
            if(sflag==1) then
              VariableName='Jsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Jtsh
            if(tsflag==1) then
              VariableName='Jtsh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jtsh'//trim(adjustl(nstr))//'.dat')
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            ! Printout Jtrh
            if(trflag==1) then
              VariableName='Jtrh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jtrh'//trim(adjustl(nstr))//'.dat')
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            if(aflag==1) then
              VariableName='Rah'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rah'//trim(adjustl(nstr))//'.dat')
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
            endif
            if(nflag==1) then
              VariableName='Rnh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Rnh'//trim(adjustl(nstr))//'.dat')
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Rtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOfh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOah(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOnh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOtsh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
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
                call writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,RHOtrh(:,ndb+mm),
     &timehdata(ndb+mm),notime(i),61,VariableName)
                tmp_Nelsrc(1,:)=0
                tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                call well_tecplot_geometry_3d2(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,z,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                close(61)
                mm=mm+notime(i)
              enddo
          endif
          
      return
      endsubroutine
      
      subroutine writeres_element_3D(x,y,z,nodmat,nelem,nnode,
     *nmat,NNodeMat,NodMatMat,maxnhwdata,Jfh,
     &fortime,notime,FileID,VariableName)
      IMPLICIT NONE
	integer i,j,k,n,kct
      
      integer nmat
      INTEGER nnode,nelem,maxnhwdata,NodMat(nelem,9),notime
      integer FileID
      REAL*8 x(nnode),y(nnode),z(nnode),Jfh(nmat,notime)
      real*8 fortime(maxnhwdata)
      character*20 VariableName
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,8)
      
      
      if(nmat==nelem) then
          NNodeMat=nnode
          do i=1,nnode
              material_node_number(i,1)=i
          enddo
          NodMatMat_tecplot(:,:)=NodMatMat(:,1:8)
      else
          call Convert_MaterialGrid_nodal_element_to_tecplot_format_3D(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      endif
      
!============
       do kct=1,notime
            if(kct==1) then
                write(FileID,'(A)') 'title="  "'           
                write(FileID,'(A,A,A)') 
     &  'Variables="x","y","z","',trim(adjustl(VariableName)),'"'
                write(FileID,
     &  '(A,3XF10.4,3XA,3XI,3XA,3XI,3XA,3XF10.4)') 
     &  'zone T= " time = ',fortime(kct),'" n=',NNodeMat,', e=',
     &  nmat,', datapacking=
     &  block,zonetype=febrick,
     &  varlocation=([4-6]=cellcentered),solutiontime=',fortime(kct)
            else
                write(FileID,
     &  '(A,3XF10.4,3XA,3XI,3XA,3XI,3XA,3XF10.4)')
     &  'zone T= " time = ',fortime(kct),'" n=',NNodeMat,', e=',
     &  nmat,' , datapacking=
     &  block,zonetype=febrick,
     &  varlocation=([4-6]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-3]=1), connectivitysharezone = 1,
     & solutiontime=',fortime(kct)
	      endif
	       
         if(kct==1) then
           do n=1,NNodeMat
              write(FileID,*) X(material_node_number(n,1))
           enddo    
           do n=1,NNodeMat
              write(FileID,*) Y(material_node_number(n,1))
           enddo 
           do n=1,NNodeMat
              write(FileID,*) z(material_node_number(n,1))
           enddo
         endif
         
         do n=1,nmat
              write(FileID,*)Jfh(n,kct)
         enddo     
         if(kct==1) then
             DO n = 1 , nmat
              WRITE (FileID,'(<8>(1xI8))') 
     & (NodMatMat_tecplot(n,k),k = 1,8)
             ENDDO
         endif
      enddo
      
      
	return
      endsubroutine
      real*8 function fz(v)
      ! Zero for NaN/Inf (exponent all ones) so Tecplot accepts the file.
      ! Bit test: signaling NaNs trap on float compares.
      implicit none
      real*8 v
      integer*8 m
      m=int(z'7FF0000000000000',8)
      if(iand(transfer(v,m),m)==m) then
          fz=0d0
      else
          fz=v
      endif
      end function

!********************************************************************************!
! Well markers appended to O-Plot-Stress#.dat: 2D markers for 2D models,
! line3D geometry (as in O-material_tecplot.dat) for 3D models.
      subroutine well_tecplot_state(ModDims23,Nelsrc,Nsourc,Nodhead,
     &              Nhead,x,y,z,Nnode,idhead,ids,FileID)
      IMPLICIT NONE
      Integer ModDims23,Nsourc,Nhead,Nnode,idhead,ids,FileID
      Integer Nelsrc(*),Nodhead(*)
      real*8 x(Nnode),y(Nnode),z(Nnode)
      Integer nsrc(1),nobs

      if(ModDims23==3) then
          nsrc(1)=Nsourc
          nobs=0
          if(idhead==1) nobs=Nhead
          call well_tecplot_geometry_3d2(nsrc,Nodhead,Nhead,
     &              max(Nsourc,1),x,y,z,Nnode,nobs,
     &              Nelsrc,1,ids,FileID)
      else
          call well_tecplot_geometry_1(Nelsrc,Nsourc,Nodhead,Nhead,
     &              x,y,Nnode,idhead,ids,FileID)
      endif
      return
      endsubroutine
