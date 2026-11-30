
!	read secondary information file
	subroutine InputSecondaryInfo(filedata,
     *    Kxflag,cx,cy,var,model,
     *    Ssflag,cxs,cys,vars,models,
     &    Alphaflag,cxa,cya,vara,modela,
     &    nflag,cxn,cyn,varn,modeln,
     *    tsflag,cxwcs,cywcs,varwcs,modelwcs,
     &    trflag,cxwcr,cywcr,varwcr,modelwcr,
     &    nmat,HomoFlag,nzone)
      use material
	implicit none
      
	integer i,j
      logical found
	character*64 filedata
	integer nmat

      integer nzone,HomoFlag
      integer Kxflag,Kyflag,Porflag,Ssflag
      integer Alphaflag, betaflag, xnflag, xmflag
      integer Alphawflag, betawflag, tsflag, trflag
      integer nflag
      
      real*8 cx,cy,cz,var
        real*8 cxky,cyky,varky
          real*8 cxpor,cypor,varpor
      real*8 cxs,cys,vars
        real*8 cxax,cyax,varax
      real*8 cxa,cya,vara
        real*8 cxbx,cybx,varbx
      real*8 cxn,cyn,varn
        real*8 cxay,cyay,varay
        real*8 cxby,cyby,varby
        real*8 cxat,cyat,varat
        real*8 cxbt,cybt,varbt
          real*8 cxwcs,cywcs,varwcs
          real*8 cxwcr,cywcr,varwcr
          real*8 cxdlong,cydlong,vardlong
          real*8 cxdtr,cydtr,vardtr
          real*8 cxdmol,cydmol,vardmol
          real*8 cxbulkd,cybulkd,varbulkd
      integer model,modelky,modelpor,models
      integer modelax,modelbx,modelay,modelby
      integer modelat,modelbt,modelwcs,modelwcr
      integer modeldlong,modeldtr,modeldmol,modelbulkd
      integer modela,modeln


	open(unit=44,file=filedata,status='old')
      !!! Code is till needed to be modified to metrix form.
      !!! Currentlu, can only use single zone.
      read(44,*) nzone
      !nzone = 1
      do i=1,1 !nzone
	read(44,*) HomoFlag        !=1 homogeneous =otherwise heterogeneous
	read(44,*) Kxflag,Kyflag,Porflag,Ssflag !=1 to be estimated;  otherwise = not to be estimated  saturated parameters
	if (Kxflag==1 .or. Kyflag==1) then
	  Kxflag = 1
	endif
	
	read(44,*) Alphaflag, betaflag, xnflag, xmflag !=1 to be estimated;  otherwise = not to be estimated  unsaturated hydraulic conductivity parameters
	read(44,*) Alphawflag, betawflag, tsflag, trflag ! moisture retention
      
      found=.false.
      do j=1,nmat
          if(idm_matgrid(j)==1) found=.true. ! Currently, does not consider idm==3. yu-li 2016.07
      enddo
      if(found==.false.) then ! If VGM model, a=alphak in K(h) and C(h), 
                              !               n=betak in K(h) and C(h).
	  if (Alphaflag==1 .or. xnflag==1 .or. Alphawflag==1 ) then
	    Alphaflag = 1
	  else
	    Alphaflag = 0
        endif
        
	  if (betaflag==1 .or. xmflag==1 .or. betawflag==1 ) then
	    nflag = 1
	  else
	    nflag = 0
        endif
      else ! If exp model, a=alphak in K(h), 
           !               n=alphat in C(h).
        if (Alphaflag==1 .or. xnflag==1) then
	    Alphaflag = 1
	  else
	    Alphaflag = 0
        endif
        if (Alphawflag==1 ) then
	    nflag = 1
	  else
	    nflag = 0
        endif
      endif
	
	
	! Hydraulic conductivity
	read(44,*) cx,cy,var,model
!cx :correlation scale of "f" at x coordinate
!cy :correlation scale of "f" at y coordinate
!var:variance of "f"
!model:model code for f
      read(44,*) cxky,cyky,varky,modelky
      
      ! Porosity
      read(44,*) cxpor,cypor,varpor,modelpor
      
      ! Specific storage
      read(44,*) cxs,cys,vars,models
!cxs:correlation scale of "s" at x coordinate
!cys:correlation scale of "s" at y coordinate
!vars:variance of specific storage;
!model:model code for s
      
      ! Unsaturated hydraulic conductivy K(h) parameter
      read(44,*) cxax,cyax,varax,modelax
      cxa = cxax
      cya = cyax
      vara = varax
      modela = modelax
!cxa:correlation scale of "a" at x coordinate
!cya:correlation scale of "a" at y coordinate
!vara:variance of "a"
!modela:model code for a
      read(44,*) cxbx,cybx,varbx,modelbx
      cxn = cxbx
      cyn = cybx
      varn = varbx
      modeln = modelbx
!cxn:correlation scale of "n" at x coordinate
!cyn:correlation scale of "n" at y coordinate
!czn:correlation scale of "n" at z coordinate
!varn:variance of "n"
!modeln:model code for n
      read(44,*) cxay,cyay,varay,modelay
      read(44,*) cxby,cyby,varby,modelby
      
      ! Unsaturated moisture release curve theta(h) parameter
      read(44,*) cxat,cyat,varat,modelat
      ! If exp model
      if(found==.true. .and. nflag==1) then
          cxn = cxat
          cyn = cyat
          varn = varat
          modeln = modelat
      endif
      read(44,*) cxbt,cybt,varbt,modelbt
      
      ! Saturated volumetric water content
      read(44,*) cxwcs,cywcs,varwcs,modelwcs
      ! Residual volumetric water content
      read(44,*) cxwcr,cywcr,varwcr,modelwcr
      ! Longitudinal dispersivity
      read(44,*) cxdlong,cydlong,vardlong,modeldlong
      ! Transverse dispersivity
      read(44,*) cxdtr,cydtr,vardtr,modeldtr
      ! Molecular diffusion
      read(44,*) cxdmol,cydmol,vardmol,modeldmol
      ! Bulk density
      read(44,*) cxbulkd,cybulkd,varbulkd,modelbulkd
      
      enddo
      
      close(44)
	
	return
	end subroutine InputSecondaryInfo
******************************************************************************
******************************************************************************
      subroutine BulidNodMatMat(nmat,NodMatMat,nelem,
     &NodMat,x,y,nnode)
      !================================================================================!
      ! Build the relationship between nodes and element on the material grid.         !
      ! Yu-Li 2016.01.11 Separate material and computational grid.                     !
      !================================================================================!
      IMPLICIT NONE
      integer i,j
      integer n1,n2,n3,n4
      real*8 maxx,maxy,minx,miny
      integer nelem,nodmat(nelem,5)
      integer Nmat,NodMatMat(nmat,5)
      integer nnode
      real*8 x(nnode),y(nnode)
      
      
      ! NodMatMat Format
      ! 1-4 denote node number of the material grid, 5 denotes material zone.
      ! Material grid and computational grid use the same node number.
      ! For instance, if there's four computational grids inside a material grid,
      ! 
      !  Mat.     Comp.
      !  ____     __ __
      ! |    |   |__|__|
      ! |____|   |__|__|
      ! 
      !   Node Number
      ! 7    9   7  8  9
      !          4  5  6
      ! 1    3   1  2  3
      ! 
      
      ! If the comp. grid is identical to the mat. grid
      if(nmat==nelem) then
        NodMatMat(:,1) = NodMat(:,1)
        NodMatMat(:,2) = NodMat(:,2)
        NodMatMat(:,3) = NodMat(:,3)
        NodMatMat(:,4) = NodMat(:,4)
        
        return
      endif
      
      do i=1,nmat
        maxx = -1
        maxy = -1
        minx = 10**10
        miny = 10**10
        do j=1,nelem
            if(nodmat(j,5)==i) then
                if(x(nodmat(j,1)) <= minx .and. 
     &                                y(nodmat(j,1)) <= miny) then
                    minx = x(nodmat(j,1))
                    miny = y(nodmat(j,1))
                    n1 = nodmat(j,1)
                endif
                if(x(nodmat(j,2)) >= maxx .and. 
     &                                y(nodmat(j,2)) <= miny) then
                    maxx = x(nodmat(j,2))
                    miny = y(nodmat(j,2))
                    n2 = nodmat(j,2)
                endif
                if(x(nodmat(j,3)) >= maxx .and. 
     &                                y(nodmat(j,3)) >= maxy) then
                    maxx = x(nodmat(j,3))
                    maxy = y(nodmat(j,3))
                    n3 = nodmat(j,3)
                endif
                if(x(nodmat(j,4)) <= minx .and. 
     &                                y(nodmat(j,4)) >= maxy) then
                    minx = x(nodmat(j,4))
                    maxy = y(nodmat(j,4))
                    n4 = nodmat(j,4)
                endif
            endif
        enddo
        NodMatMat(i,1) = n1
        NodMatMat(i,2) = n2
        NodMatMat(i,3) = n3
        NodMatMat(i,4) = n4
      enddo
      
      
      return
      !================================================================================!
      ! Build the relationship between nodes and element on the material grid.         !
      !================================================================================!
      endsubroutine BulidNodMatMat
      
C***********************************************************************
C-- this subroutine reads in the material properties
C***********************************************************************
 
      SUBROUTINE MATDAT(Kprob,Nmat,Nout,Nodmat,nelem)
	use material
      IMPLICIT NONE
!*--********************************************************************
!A INPUT  - KPROB
!A INPUT  - NMAT
!A INPUT  - NOUT
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
! calls       ** NOTHING **
! called by   MAINSB
! modifies    /MAT/    AK1      AK2      AK3      ALPHAK   ALPHAT
!             BETAK    BETAT    BULKD    DLONG    DMOL     DTR
!             IDM      POR      SATK     SS       VLAMDA   WCR
!             WCS
! uses value  /MAT/    AK1      AK2      AK3      ALPHAK   ALPHAT
!             BETAK    BETAT    BULKD    DLONG    DMOL     DTR
!             IDM      POR      SATK     SS       VLAMDA   WCR
!             WCS
! local vars  M        MODEL
! uses PARAMs NSL
!*++********************************************************************

C*** Start of declarations inserted by SPAG
      INTEGER  Kprob , m , Nmat , Nout 
C*** End of declarations inserted by SPAG
      CHARACTER*16 model(4)
      DATA model/' VAN GENUCHTEN' , ' EXPONENTIAL' , ' GARDNER-RUSSO ' ,
     &     ' BROOKS-COREY'/
      INTEGER nelem
      integer Nodmat(nelem,5)
      
      
      DO m = 1,Nmat
        READ (15,*) 
     &  SATK_MatGrid(1,m),SATK_MatGrid(2,m),POR_MatGrid(m),SS_MatGrid(m)
      ENDDO
      DO m = 1,Nmat
        READ (15,*) ALPHAK_MatGrid(1,m),BETAK_MatGrid(1,m),
     &             ALPHAK_MatGrid(2,m),BETAK_MatGrid(2,m),IDM_MatGrid(m)
      ENDDO
      DO m = 1,Nmat
        READ (15,*) ALPHAT_MatGrid(m),BETAT_MatGrid(m),WCS_MatGrid(m),
     &              WCR_MatGrid(m)
      ENDDO
      if(Kprob > 2) then			!! Format change yu-li
      DO m = 1,Nmat
        READ (15,*) DLONG_MatGrid(m),DTR_MatGrid(m),DMOL_MatGrid(m),
     &              BULKD_MatGrid(m)
      ENDDO
      
C------ Read chemical reaction parameter
      read (15,*) !partition_coef			!! Format change yu-li
      READ (15,*) AK1    ! forward rate coefficient
      READ (15,*) AK2    ! backward rate coefficient
      READ (15,*) AK3    ! equilibrium constant
      READ (15,*) VLAMDA ! decay constant
      endif			!! Format change yu-li
      close(15)
      
      
      ! Yu-Li 2016.01.11 Separate material and computational grid start.
      DO m = 1 , nelem
        SATK(1,m) = SATK_MatGrid(1,Nodmat(m,5))
        SATK(2,m) = SATK_MatGrid(2,Nodmat(m,5))
        POR(m) = POR_MatGrid(Nodmat(m,5))
        SS(m) = SS_MatGrid(Nodmat(m,5))
        
        ALPHAK(1,m) = ALPHAK_MatGrid(1,Nodmat(m,5))
        BETAK(1,m) = BETAK_MatGrid(1,Nodmat(m,5))
        ALPHAK(2,m) = ALPHAK_MatGrid(2,Nodmat(m,5))
        BETAK(2,m) = BETAK_MatGrid(2,Nodmat(m,5))
        IDM(m) = IDM_MatGrid(Nodmat(m,5))
        
        ALPHAT(m) = ALPHAT_MatGrid(Nodmat(m,5))
        BETAT(m) = BETAT_MatGrid(Nodmat(m,5))
        WCS(m) = WCS_MatGrid(Nodmat(m,5))
        WCR(m) = WCR_MatGrid(Nodmat(m,5))

        if(Kprob > 2) then
          DLONG(m) = DLONG_MatGrid(Nodmat(m,5))
          DTR(m) = DTR_MatGrid(Nodmat(m,5))
          DMOL(m) = DMOL_MatGrid(Nodmat(m,5))
          BULKD(m) = BULKD_MatGrid(Nodmat(m,5))
        endif
      ENDDO
      ! Yu-Li 2016.01.11 Separate material and computational grid end.
      
      
      IF ( Nout/=1 ) RETURN
C--   Write Saturated flow and transport properties
 
      IF ( Kprob<=2 ) WRITE (11,1101)
      IF ( Kprob>2 ) WRITE (11,1102)
      DO m = 1 , Nmat
        IF ( Nout==1 .AND. Kprob<=2 ) WRITE (11,1103) m , SATK(1,m) ,
     &       SATK(2,m) , POR(m) , SS(m)
        IF ( Nout==1 .AND. Kprob>2 ) WRITE (11,1103) m , SATK(1,m) ,
     &       SATK(2,m) , POR(m) , SS(m) , DLONG(m) , DTR(m) , DMOL(m) ,
     &       BULKD(m)
      ENDDO
      
      IF ( Nout==1 ) then
C--   Write unsaturated hydraulic properties
      WRITE (11,1104)
      DO m = 1 , Nmat
        WRITE (11,1106) m , ALPHAK(1,m) , BETAK(1,m) ,
     &                  ALPHAK(2,m) , BETAK(2,m) ,model(IDM(m)+1)
      ENDDO
      
C--   write moisture release curve parameter
      WRITE (11,1107)
      DO m = 1 , Nmat
        WRITE (11,1106) m , ALPHAT(m) , BETAT(m) , WCS(m) , WCR(m)
      ENDDO
C--   Write chemical reaction parameters
      WRITE (11,1108)
      DO m = 1 , Nmat
        WRITE (11,1106) m , AK1 , AK2 , AK3 , VLAMDA
      ENDDO
      
      endif ! End of IF ( Nout==1 ) then
      
      RETURN
 
 
 1101 FORMAT (///,' -SATURATED HYDRAULIC PROPERTIES- ',//,' MATERIAL',
     &        7X,'K1',13X,'K2',10X,'POROSITY',10X,'SS',/)
 1102 FORMAT (///,' -SATURATED HYDRAULIC AND TRANSPORT PROPERTIES- ',//,
     &        ' MATERIAL',7X,'K1',13X,'K2',11X,'POROSITY',10X,'SS',10X,
     &        'LONG. DISP.',3X,'TRANS. DISP.',5X,'MOL. DIFF.',4X,
     &        'BULK DNSTY',/)
 1103 FORMAT (I6,E17.5,7E15.5)
 1104 FORMAT (//,' -UNSATURATED HYDRAULIC CONDUCTIVITY PARAMETERS- ',
     &        //' MATERIAL',5X,'ALPHA X',8X,'BETA X',9X,'ALPHA Y',9X,
     &        'BETA Y',5X,'MODEL USED',/)
 1106 FORMAT (I6,E17.5,3E15.5,2X,A16)
 1107 FORMAT (//,' -MOISTURE RELEASE CURVE PARAMETERS- ',//,' MATERIAL',
     &        5X,' ALPHA ',9X,'BETA',10X,'THETAS',9X,'THETAR',/)
 1108 FORMAT (//,' -Chemical Reaction PARAMETERS- ',//,' Material',5X,
     &        ' AK1 ',9X,'Ak2',10X,'Ak3',9X,'Decay Const',/)
 
      END SUBROUTINE MATDAT
      
      subroutine MatCenter0(MatCenter,nmat,nodmatmat,
     & x,y,z,nnode,nprocs,myrank,printout)
      implicit none
      
      ! MPI
      include 'mpif.h'
      integer nprocs,myrank,ierr
      integer istart,iend
      
      integer nodmatmat(nmat,9),nmat,nnode,printout
      real*8 MatCenter(nmat,4),x(nnode),y(nnode),z(nnode)
      
      integer i,j,k,m,n
      integer count2(nmat),nus
      
      MatCenter(:,:)=0
      count2(:)=0
      do i=1,nmat
          MatCenter(i,1)=i
          
          nus=4
          IF(nodmatmat(i,3).EQ.nodmatmat(i,4)) NUS=3
          do j=1,nus
              k=nodmatmat(i,j)
              MatCenter(i,2)=MatCenter(i,2)+x(k)
              MatCenter(i,3)=MatCenter(i,3)+y(k)
              !MatCenter(i,4)=MatCenter(in,4)+z(k)
              count2(i)=count2(i)+1
          enddo
      enddo
      do i=1,nmat
          MatCenter(i,2)=MatCenter(i,2)/count2(i)
          MatCenter(i,3)=MatCenter(i,3)/count2(i)
          !MatCenter(i,4)=MatCenter(i,4)/count2(i)
      enddo
      
      if(myrank==0) then
      if(printout==1) then
          do i=1,nmat
              write(23,'(F8.0,2(1Xf20.8))') 
     & MatCenter(i,1),MatCenter(i,2),MatCenter(i,3)!,MatCenter(i,4)
          enddo
          close(23)
      endif
      endif
      
      return
      endsubroutine