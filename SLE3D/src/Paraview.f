      ! Printout criteria at each iteration.
      subroutine printout_criteria_paraview(
     & nobs,chisq,ohisq,niter,restart_niter,
     & diflh,L1,L2,L2_avg,L2_std,L2_cor,bigdif,werr,
     & fflag,tol1,tol2,evar,pvar,
     & sflag,tols1,tols2,evars,pvars,
     & aflag,tola1,tola2,evara,pvara,
     & nflag,toln1,toln2,evarn,pvarn,
     & tsflag,tolts1,tolts2,evarts,pvarts,
     & trflag,toltr1,toltr2,evartr,pvartr,
     & pflag,pflag2,pflag3,
     & tolp1,tolp2,evarp,pvarp,
     & bchflag,tolBCH1,tolBCH2,evarBCH,pvarBCH)
      
      implicit none
      
      integer niter,restart_niter
      integer nobs
      integer fflag,sflag,aflag,nflag,tsflag,trflag,
     & pflag,pflag2,pflag3,bchflag
      real*8 chisq(5),ohisq(5),diflh,L1,L2,L2_avg,L2_std,L2_cor,
     & bigdif,werr,
     & tol1,tol2,evar,pvar,
     & tols1,tols2,evars,pvars,
     & tola1,tola2,evara,pvara,
     & toln1,toln2,evarn,pvarn,
     & tolts1,tolts2,evarts,pvarts,
     & toltr1,toltr2,evartr,pvartr,
     & tolp1,tolp2,evarp,pvarp,
     & tolBCH1,tolBCH2,evarBCH,pvarBCH
      
      
      ! Paraview
      if(niter==1) then
          open(unit=98,file='O-criteria.csv')
	    write(98,'(23a)') '" A","iter.",','"L2",',
     & '"L1",','"Loo",','"stabilizer",','"Var(lnK)",','"Var(lnSs)"'
      else
          open(unit=98,file='O-criteria.csv',ACCESS='APPEND')
      endif
      write(98,'(A,1XI,6(A,2Xe17.8))') '0,',(niter+restart_niter),',',
     & L2,',',L1,',',bigdif,',',werr,',',evar,',',evars
      close(98)
          
      return
      endsubroutine
      
      subroutine Printout_Est_Field_paraview(x,y,nodmat,nodel,locate,
     * nelem,nnode,nmat,NNodeMat,NodMatMat,niter,restart_niter,
     * HomoFlag,oldnmat,isize,
     * fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,nflag,Rnnr_dia,
     * tsflag,Rtstsr_dia,trflag,Rtrtrr_dia)
      
      use material
      implicit none
      
      integer nelem,nnode,nmat,NNodeMat
      integer Nodmat(Nelem,9),NodMatMat(nmat,9),nodel(nnode,32),
     & locate(nnode)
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
      
      character*100 nstr
      CHARACTER*400 path_current,path_subfolder,folder_name
      
      
      ! Get current directory path
      CALL getcwd(path_current) ! Get current directory path
      
      if(fflag==1) then
          ! Get folder name
          folder_name='O-kestimate'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=61,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.dat')
          write(61,'(A)') 'title="  "'           
          write(61,'(A)') 
    ! &  'Variables="x","y","z","Pert. ln(K)","Var. ln(K)","Ksat"'
     &  'Variables="x","y","Pert. ln(K)","Var. ln(K)","Ksat"'
         
         ! Computational element.
         tmp_SATK2 = transpose(SATK(:,:)) ! To avoid warning message.
         do i=1,nelem
             n=nodmat(i,5)
             Rffr_dia2(i)=Rffr_dia(n)
         enddo
        
    !     call writeres_node3(x,y,NodMat,nelem,nnode,nmat,
    ! & NodMatMat,niter,restart_niter,61,nodel,locate,
    ! & tmp_SATK2(:,1),Rffr_dia2)
         call writeres_zone41(x,y,nodmat,nelem,nnode,
     & oldnmat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & tmp_SATK2(:,1),Rffr_dia2)
         close(61)
         
      endif
      
      if(sflag==1) then
          ! Get folder name
          folder_name='O-sestimate'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=61,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.dat')
          write(61,'(A)') 'title="  "'       
          write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(Ss)","Var. ln(Ss)","Ss"'
        
         ! Computational element.
         do i=1,nelem
             n=nodmat(i,5)
             Rffr_dia2(i)=Rssr_dia(n)
         enddo
        
    !     call writeres_node3(x,y,NodMat,nelem,nnode,nmat,
    ! & NodMatMat,niter,restart_niter,61,nodel,locate,
    ! & SS,Rffr_dia2)
         call writeres_zone41(x,y,nodmat,nelem,nnode,
     & oldnmat,NodMatMat,niter,restart_niter,61,HomoFlag,
     & SS,Rffr_dia2)
         close(61)
      endif
      
      return
      endsubroutine
      
      subroutine delete_file(niter,path_current,path_subfolder,
     & folder_name)
      USE IFPORT, ONLY: MAKEDIRQQ
      implicit none
      
      integer niter
      character*100 nstr
      
      logical dirExists
      CHARACTER*400 path_current,folder_name
      CHARACTER*400 path_subfolder
      
      integer i,j,k,m,n
      
      
      path_subfolder=trim(adjustl(path_current))//
     &'\'//trim(adjustl(folder_name))
      
      ! Check whether new folder exits or not 
      if(niter==1) then
      inquire(directory=path_subfolder,exist=dirExists)
      if (dirExists) then
          write(*,*) 
     &  "Directory already exists: '"//trim(folder_name)//"'"
        !write(*,*) 'Please delete it.'
        !call deldirqq(trim(adjustl(path_subfolder)))
        
          do i=1,1000
              ! Delete .dat
              write(nstr,*) i
              open(unit=61,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.dat',iostat=m,STATUS='OLD')
              if(m>0) then
                  exit
              else
                  close(61, status='delete')
              endif
          enddo
          do i=1,1000
              ! Delete .csv
              write(nstr,*) i
              open(unit=61,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv',iostat=m,STATUS='OLD')
              if(m>0) then
                  exit
              else
                  close(61, status='delete')
              endif
          enddo
        !return
      else
        write(*,*) 
     &  "Creating new directory: '"//trim(path_subfolder)//"'"
        if (MAKEDIRQQ(trim(adjustl(path_subfolder)))) continue ! result ignored (.false. if dir exists)
      endif
      endif
      
      return
      endsubroutine
      
      subroutine writeres_zone41(x,y,nodmat,nelem,nnode,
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
      
      write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',nnode,', e=',
     &  nelem,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
      
      do n=1,nnode
          write(FileID,*) X(n)
      enddo    
      do n=1,nnode
          write(FileID,*) Y(n)
      enddo
         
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
      
      DO n = 1 , nelem
          WRITE (FileID,*) (NodMat(n,k),k = 1,4)
      ENDDO
      
	return
	endsubroutine
      
      SUBROUTINE OUTPUT_paraview(C,Kp,Nb,Nc,Nn,No,Np,P,
     & Q,Q1,Q2,T,X,Y,Iprint,Nelem,Time,Nodmat,kfltyp,nout,timep,p1,kct)
      IMPLICIT NONE
      
      REAL*8 C , P , Q , Q1 , Q2 , T , Time , X , Y,timep,p1(Nn)
      INTEGER Iprint , Kp , Nb , Nc , Nelem , Nn , No , Np,Nodmat
      integer kfltyp,nout !JX,
	
      DIMENSION C(Nc) , Nb(Np) , P(Nn) , Q(Nn) , Q1(Nn) , Q2(Nn) ,
     &          T(Nn) , X(Nn) , Y(Nn), Nodmat(Nelem,9)
      
      integer kct
      character*100 nstr
      CHARACTER*400 path_current,path_subfolder,folder_name
      
      integer i,j,k,m,n
 
      
      ! Get current directory path
      CALL getcwd(path_current) ! Get current directory path
      
      ! Get folder name
      write(nstr,*) kct
      folder_name='O-Plot-Stress'//trim(adjustl(nstr))
      call delete_file(Iprint+1,path_current,path_subfolder,
     & folder_name)
          
      write(nstr,*) Iprint
      open(unit=61,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.dat')
      WRITE (61,'(a)') 'title = "  "'
      WRITE (61,'(a)') 'variables = "x","y","p","H",
     &"moisture","fluxx","fluxy","conc."'
      if(Nodmat(1,3)==Nodmat(1,4) .OR. Nodmat(1,4)==0 ) then
          WRITE (61,1108)  Time , Nn , Nelem 
      else
          WRITE (61,1109)  Time ,  Nn ,  Nelem 
          !WRITE (61,1112)  Time ,  Nn ,  Nelem ,Time
      endif
      
      IF ( Nc==1 ) THEN
          if(kfltyp>0) then
            DO i = 1 , Nn
              WRITE (61,99001) X(i),Y(i),P(i),y(i)+p(i),T(i),Q1(i),
     & Q2(i),0.0
            ENDDO
          else
            DO i = 1 , Nn
              WRITE (61,99001) X(i),Y(i),P(i),P(i),T(i),Q1(i),
     & Q2(i),0.0
            ENDDO
          endif
      ELSE
C----------------------end of modification by Yeh-------------------
  !      if(Nodmat(n,3)==Nodmat(n,4) .OR. Nodmat(n,4)==0 ) then   !JSC, quote this line
          if(kfltyp>0) then
	      DO i = 1 , Nn
                WRITE (61,99001) X(i),Y(i),P(i),p(i)+y(i),T(i),
     &                    Q1(i),Q2(i),C(i)
            ENDDO
	    else
	      DO i = 1 , Nn
                WRITE (61,99001) X(i),Y(i),P(i),p(i),T(i),
     &                    Q1(i),Q2(i),C(i)
            ENDDO
          endif
      ENDIF
      
      do n=1,nelem
          WRITE (61,'(4(1xi7))') (Nodmat(n,k),k = 1,4)
      enddo
      
      close(61)
 
      RETURN
99001 FORMAT (8E15.6E3)
 1108 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=triangle')
 1109 format ('zone T="',E14.6,'" n=',i6,', e=',i6,
     &	', f=fepoint' , ', et=quadrilateral')
      END SUBROUTINE
      
      subroutine printout_h_scatter_plot_paraview(niter,ihead,kfltyp,
     &maxnhwdata,hdata,hdatait,L1,L2,L2_avg,L2_std,L2_cor,
     &y,nnode,restart_niter,porw,nhwdaet,nctimes)
      !================================================================================!
      ! Printout head scatter plot at each iteration.
      !================================================================================!
      IMPLICIT NONE
      
      integer niter,ihead,kfltyp,maxnhwdata,nnode,nhwdaet(nctimes),
     & nctimes
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & L1,L2,L2_avg,L2_std,L2_cor,y(nnode)
      character*2 porw(maxnhwdata)
      
      integer j,kct,ndb,nde
      real*8 tmp
      real*8 initialhead(nnode),initialhead2(maxnhwdata),
     & initialhead_tmp(nctimes,nnode)
      
      real*8 slope,CONST,CORR
      real*8 slope_d,CONST_d,CORR_d
      
      ! Restart
      integer restart_niter
      
      ! Flux and Moisture
      integer HeadAmount,FluxxAmount,FluxyAmount,
     & FluxAmount,FluxallAmount,MoistureAmount,ConcAmount
      real*8 obs_hdata(maxnhwdata,2),sim_hdata(maxnhwdata)            ! Pressure head
      real*8 obs_drawdown(maxnhwdata),sim_drawdown(maxnhwdata)        ! Drawdown
      real*8 obs_total_hdata(maxnhwdata),sim_total_hdata(maxnhwdata)  ! Total head
      real*8 obs_fluxx(maxnhwdata),sim_fluxx(maxnhwdata)              ! Flux x
      real*8 obs_fluxy(maxnhwdata),sim_fluxy(maxnhwdata)              ! Flux y
      real*8 obs_flux(maxnhwdata),sim_flux(maxnhwdata)                ! Flux scalar
      real*8 obs_fluxall(maxnhwdata),sim_fluxall(maxnhwdata)          ! Flux x+y+scalar
      real*8 obs_moisture(maxnhwdata),sim_moisture(maxnhwdata)        ! Water content
      real*8 obs_conc(maxnhwdata),sim_conc(maxnhwdata)                ! Concentration
      
      character*100 nstr
      CHARACTER*400 path_current,path_subfolder,folder_name
      
      
      ! Pick data out by its measurement type.
      HeadAmount=0
      FluxxAmount=0
      FluxyAmount=0
      FluxAmount=0
      FluxallAmount=0
      MoistureAmount=0
      ConcAmount=0
      do j=1,maxnhwdata
          if(porw(j)=='p') then
              HeadAmount=HeadAmount+1
              obs_hdata(HeadAmount,1)=hdata(j,1)
              obs_hdata(HeadAmount,2)=hdata(j,2)
              sim_hdata(HeadAmount)=hdatait(j)
          elseif(porw(j)=='q1') then
              FluxxAmount=FluxxAmount+1
              obs_fluxx(FluxxAmount)=hdata(j,2)
              sim_fluxx(FluxxAmount)=hdatait(j)
          elseif(porw(j)=='q2') then
              FluxyAmount=FluxyAmount+1
              obs_fluxy(FluxyAmount)=hdata(j,2)
              sim_fluxy(FluxyAmount)=hdatait(j)
          elseif(porw(j)=='q') then
              FluxAmount=FluxAmount+1
              obs_flux(FluxAmount)=hdata(j,2)
              sim_flux(FluxAmount)=hdatait(j)
          elseif(porw(j)=='w') then
              MoistureAmount=MoistureAmount+1
              obs_moisture(MoistureAmount)=hdata(j,2)
              sim_moisture(MoistureAmount)=hdatait(j)
          elseif(porw(j)=='c') then
              ConcAmount=ConcAmount+1
              obs_conc(ConcAmount)=hdata(j,2)
              sim_conc(ConcAmount)=hdatait(j)
          endif
          if(porw(j)=='q1' .or. porw(j)=='q2' .or. porw(j)=='q') then
              FluxallAmount=FluxallAmount+1
              obs_fluxall(FluxallAmount)=hdata(j,2)
              sim_fluxall(FluxallAmount)=hdatait(j)
          endif
      enddo
      
      if(HeadAmount==0) return
      
      ! Convert pressure head to total head
      if(ihead>0 .and. kfltyp>=1) then
        do j=1,HeadAmount
            sim_total_hdata(j) = sim_hdata(j) + y(obs_hdata(j,1))
            obs_total_hdata(j) = obs_hdata(j,2) + y(obs_hdata(j,1))
        enddo
      endif
      
      ! Get current directory path
      CALL getcwd(path_current) ! Get current directory path
      
      ! Get folder name
      folder_name='O-scatterplot_head'
      call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
      write(nstr,*) niter+restart_niter
      open(unit=91,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv')
      
      ! Printout Head
      if(ihead>0 .and. kfltyp>=1) then
          write(91,713)
      else
          write(91,712) 
      endif
712	format('Variables="A","Obs Pressure Head","Sim Pressure Head"')
713   format('Variables="A","Obs Total Head","Sim Total Head"')
	
      if(ihead>0 .and. kfltyp>=1) then
          do j=1,HeadAmount
	      write(91,'(A,1Xf14.8,2XA,2Xf14.8)') '0,',obs_total_hdata(j),
     &              ',',sim_total_hdata(j)
          enddo
      else
          do j=1,HeadAmount
	      write(91,'(A,1Xf14.8,2XA,2Xf14.8)') '0,',obs_hdata(j,2),
     &              ',',sim_hdata(j)
          enddo
      endif
	
      close(91)
      
      return
      !================================================================================!
      ! Printout head scatter plot at each iteration.
      !================================================================================!
      end subroutine
      
      subroutine printout_f_scatter_plot_paraview(niter,nmat,nnode,
     *estimated,flag,ntpump,pumpt,
     &restart_niter,ModDims23)
      use sle_dims
      !================================================================================!
      ! Printout estimated property scatter plot at each iteration.
      !================================================================================!
      USE material
      IMPLICIT NONE
      integer niter,nmat,nnode
      real*8 L1,L2
      real*8 L1_ln,L2_ln
      real*8 avg1,avg2,avg1_ln,avg2_ln,L2_avg,L2_ln_avg,
     & std1,std2,std1_ln,std2_ln,L2_std,L2_ln_std,
     & L2_cor,L2_ln_cor
      
      integer i,j
      real*8 slope,CONST,CORR
      real*8 slope_ln,CONST_ln,CORR_ln
      
      integer flag,fflag,sflag,tsflag,pflag,dflag,bchflag
      real*8 tmp
      real*8 estimated(nmat)
      real*8 ln_estimated(nmat)
      
      real*8 truef(nmat)
      real*8 ln_truef(nmat)
      
      ! Estimate pumping rate
      integer nctimes,nsourc
	integer TomoNcelsrc
	real*8 TomoQcsrc,tomostarttime,tomoendtime
      integer ntpump
      real*8 pumpt(maxnd),tmp_pumpt(maxnd+1)
      
      ! Estimate boundary head yuli 2017.10.16
      integer nnode_BCH,count
      
      ! Restart
      integer restart_niter
      
      integer ModDims23
      
      character*100 nstr
      CHARACTER*400 path_current,path_subfolder,folder_name
      
      
      fflag=0
      if(flag==1) fflag=1
      sflag=0
      if(flag==2) sflag=1
      
      ! Read reference property
      if(fflag==1 .or. sflag==1 .or. tsflag==1 .or. dflag==1) then
        open(91,file="truematerial.dat")
        read(91,*) tmp
        if(tmp==0) then
          close(91)
          return
        endif
      endif
      if(fflag==1) then
          do j=1,nmat
              read(91,*) truef(j)
          enddo
          close(91)
      endif
      if(sflag==1) then
          if(ModDims23==2) then
              do j=1,nmat
                  read(91,*) tmp,tmp,tmp,truef(j)
              enddo
          else
              do j=1,nmat
                  read(91,*) tmp,tmp,tmp,tmp,truef(j)
              enddo
          endif
          close(91)
      endif
      
      ! Convert to nature log scale
      ln_truef(:) = log(truef(:))
      ln_estimated(:) = log(estimated(:))
      
      ! Get current directory path
      CALL getcwd(path_current) ! Get current directory path
      
      if(fflag==1) then
          ! Get folder name
          folder_name='O-scatterplot_K'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=91,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv')
      
          ! Get folder name
          folder_name='O-scatterplot_lnK'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=92,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv')
      endif
      if(sflag==1) then
          ! Get folder name
          folder_name='O-scatterplot_Ss'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=91,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv')
      
          ! Get folder name
          folder_name='O-scatterplot_lnSs'
          call delete_file(niter,path_current,path_subfolder,
     & folder_name)
          
          write(nstr,*) niter+restart_niter
          open(unit=92,FILE=trim(adjustl(path_subfolder))//'\'//
     & trim(adjustl(folder_name))//
     & trim(adjustl(nstr))//'.csv')
      endif
          
      if(fflag==1) then
          write(91,'(A)') 'Variables=" A"," Reference K","Estimated K"'
          write(92,'(A)') 
     & 'Variables=" A"," Reference ln(K)","Estimated ln(K)"'
      endif
      if(sflag==1) then
         write(91,'(A)') 'Variables=" A"," Reference Ss","Estimated Ss"'
          write(92,'(A)') 
     & 'Variables=" A"," Reference ln(Ss)","Estimated ln(Ss)"'
      endif
      
	do j=1,nmat
          write(91,'(A,1XE12.5,2XA,2XE12.5)') 
     & '0,',truef(j),',',estimated(j)
          !write(91,'(f20.8,2X,f20.8)') truef(j),estimated(j)
          write(92,'(A,1Xf14.8,2XA,2Xf14.8)') 
     & '0,',ln_truef(j),',',ln_estimated(j)
	enddo
      close(91)
      close(92)
      
      return
      !================================================================================!
      ! Printout K scatter plot at each iteration.
      !================================================================================!
      end subroutine
      
      subroutine printout_FwdObs_Stress_paraview(kct,kprob,Nhead,
     &kfltyp,x,y,nnode,observationame,nodhead,max_nhead,count,
     &obvtime,obvhead_pressure,obvhead_total,obvmoisture,obvconc,
     &obvfx,obvfy,numt)
      !================================================================================!
	! Printout_FwdObs_Stress                                                         !
	!================================================================================!   
      implicit none
	  
	integer kct,kprob,Nhead,kfltyp,nnode,
     &nodhead(max_nhead),max_nhead
      real*8 x(nnode),y(nnode)
      
      integer numt,count,i,j
      real*8 :: obvtime(numt),obvhead_pressure(Nhead,numt),
     &obvhead_total(Nhead,numt),
     &obvmoisture(Nhead,numt),obvconc(Nhead,numt),
     &obvfx(Nhead,numt),obvfy(Nhead,numt)
      character*40 observationame(Nhead)
      character*64 nstr
      
      real*8 obvdata(Nhead,numt)
      
      CHARACTER*400 path_current,path_subfolder,folder_name
      
      
      ! Read data from hydrograph-temp
      OPEN (4,FILE = 'hydrograph-temp')
      count=0
      DO WHILE (.NOT. EOF(4))
          count = count + 1
          IF ( Kprob==3 .OR. Kprob==4 ) THEN
              READ (4, *) obvtime(count),
     &  (obvhead_pressure(i,count),obvhead_total(i,count),
     &  obvfx(i,count),obvfy(i,count),
     &  obvmoisture(i,count),obvconc(i,count),i=1,Nhead)
          else
              READ (4, *) obvtime(count),
     &  (obvhead_pressure(i,count),obvhead_total(i,count),
     &  obvfx(i,count),obvfy(i,count),
     &  obvmoisture(i,count),i=1,Nhead)
          endif
      ENDDO
      close(4)
      
      
      ! Get current directory path
      CALL getcwd(path_current) ! Get current directory path
      
      ! Get folder name
      write(nstr,*) kct
      folder_name='O-FwdObs-Stress'//trim(adjustl(nstr))
      call delete_file(1,path_current,path_subfolder,
     & folder_name)
      
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\p.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvhead_pressure(i,j),','
          enddo
          write(49,'(E25.15)') obvhead_pressure(i,j)
      enddo
      close(49)
      
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\H.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvhead_total(i,j),','
          enddo
          write(49,'(E25.15)') obvhead_total(i,j)
      enddo
      close(49)
      
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\theta.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvmoisture(i,j),','
          enddo
          write(49,'(E25.15)') obvmoisture(i,j)
      enddo
      close(49)
      
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\q1.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvfx(i,j),','
          enddo
          write(49,'(E25.15)') obvfx(i,j)
      enddo
      close(49)
      
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\q2.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvfy(i,j),','
          enddo
          write(49,'(E25.15)') obvfy(i,j)
      enddo
      close(49)
      
      IF ( Kprob==3 .OR. Kprob==4 ) THEN
      open(unit=49,FILE=trim(adjustl(path_subfolder))//'\c.csv')
      write(49,'(A)',advance='no') 'VARIABLES = " A"," time",'
      do i=1,nhead
          write(49,'(A,A)',advance='no') 
     & '"',trim(adjustl(observationame(i)))
          if(i/=nhead) then
              write(49,'(A)',advance='no') '",'
          else
              write(49,'(A)') '"'
          endif
      enddo
      do j=1,count
          write(49,'(A,1XE25.15,A)',advance='no') '0,',obvtime(j),','
          do i=1,nhead-1
              write(49,'(E25.15,A)',advance='no') 
     & obvconc(i,j),','
          enddo
          write(49,'(E25.15)') obvconc(i,j)
      enddo
      close(49)
      endif
      
      return
99004  FORMAT (<7*Nhead+1>E25.15)
99005  FORMAT (<6*Nhead+1>E25.15)
      !================================================================================!
	! End of printout_FwdObs_Stress                                                  !
	!================================================================================!
      End subroutine
      
      