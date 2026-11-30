      subroutine printout_h_scatter_plot(niter,ihead,kfltyp,
     &maxnhwdata,hdata,hdatait,L1,L2,L2_avg,L2_std,L2_cor,
     &y,nnode,restart_niter,porw,nhwdaet,nctimes,ModDims23)
      !================================================================================!
      ! Printout head scatter plot at each iteration.
      !================================================================================!
      use material
      IMPLICIT NONE
      
      integer niter,ihead,kfltyp,maxnhwdata,nnode,nhwdaet(nctimes),
     & nctimes
      real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata),
     & L1,L2,L2_avg,L2_std,L2_cor,y(nnode)
      character*2 porw(maxnhwdata)
      
      integer i,j,k,m,n,kct,ndb,nde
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
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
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
      
      ! Convert pressure head to total head
      if(ERTflag/=1) then
      if(ihead>0 .and. kfltyp>=1) then
        do j=1,HeadAmount
            sim_total_hdata(j) = sim_hdata(j) + y(obs_hdata(j,1))
            obs_total_hdata(j) = obs_hdata(j,2) + y(obs_hdata(j,1))
        enddo
      endif
      else
        do j=1,HeadAmount
            m=dipole(j,1)
            k=dipole(j,2)
            sim_total_hdata(j) = sim_hdata(j) + ihead*(y(m)-y(k))
            obs_total_hdata(j) = obs_hdata(j,2) + ihead*(y(m)-y(k))
        enddo
	endif
      
      ! Read initial head
      open(unit=91,file='time_vary_h_ic.dat')
      read(91,*) tmp
      if(tmp/=1) then
          close(91)
          open(unit=91,file='node.dat')
          if(ModDims23==2) then
              do j=1,nnode
                  read(91,*) tmp,tmp,tmp,initialhead_tmp(1,j)
              enddo
          else
              do j=1,nnode
                  read(91,*) tmp,tmp,tmp,tmp,initialhead_tmp(1,j)
              enddo
          endif
          close(91)
          do kct=1,nctimes
              do j=1,nnode
                  initialhead_tmp(kct,j)=initialhead_tmp(1,j)
              enddo
          enddo
      else
          do kct=1,nctimes
              read(91,*) (initialhead_tmp(kct,j),j=1,nnode)
          enddo
          close(91)
      endif
      
      nde=0
      HeadAmount=0
      do kct=1,nctimes
          ndb=1+nde
          nde=nde+nhwdaet(kct)
          do j=ndb,nde
              if(porw(j)=='p') then
                  HeadAmount=HeadAmount+1
          initialhead2(HeadAmount)=initialhead_tmp(kct,hdata(j,1))
              endif
          enddo
      enddo
      
      
      ! Calculate drawdown
      if(ihead>0 .and. kfltyp>=1) then
          do j=1,HeadAmount
              obs_drawdown(j) = 
     *obs_hdata(j,2) - initialhead2(j) + y(obs_hdata(j,1))
              sim_drawdown(j) = 
     *sim_hdata(j) - initialhead2(j) + y(obs_hdata(j,1))
          enddo
      else
          do j=1,HeadAmount
              obs_drawdown(j) = obs_hdata(j,2) - initialhead2(j)
              sim_drawdown(j) = sim_hdata(j) - initialhead2(j)
          enddo
      endif
      
      ! Printout Head
      if(HeadAmount==0) goto 990
      if (niter<=1) then
          open(unit=91,file='O-scatterplot_head.dat')
          open(unit=92,file='O-scatterplot_drawdown.dat')
          write(91,*) 'Title = ""'
          write(92,*) 'Title = ""'
          if(ihead>0 .and. kfltyp>=1) then
            write(91,713)
            write(92,714)
          else
            write(91,712) 
            write(92,714)
          endif
712	format('Variables="Obs Pressure Head","Sim Pressure Head"')
713   format('Variables="Obs Total Head","Sim Total Head"')
714   format('Variables="Obs Drawdown","Sim Drawdown"')
          
          ! Printout 1:1 line.
          do j=91,92
          write(j,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(j,*) '1'
          write(j,*) '2'
          write(j,*) '-100 -100'
          !write(j,*) '200 200'
    !      write(j,*) minval(obs_hdata(:,2))*0.5,
    ! *                minval(obs_hdata(:,2))*0.5
          write(j,*) maxval(obs_hdata(:,2))*1.5,
     *                maxval(obs_hdata(:,2))*1.5
          enddo
      else
        open(unit=91,file='O-scatterplot_head.dat',ACCESS='APPEND')
        open(unit=92,file='O-scatterplot_drawdown.dat',ACCESS='APPEND')
      endif
      
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      if(ihead>0 .and. kfltyp>=1) then
        call MAP_UTIL_ANALY(HeadAmount,0,CONST,SLOPE,CORR,
     &          obs_total_hdata(1:HeadAmount),
     &          sim_total_hdata(1:HeadAmount))
      else
        call MAP_UTIL_ANALY(HeadAmount,0,CONST,SLOPE,CORR,
     &          obs_hdata(1:HeadAmount,2),
     &          sim_hdata(1:HeadAmount))
      endif
      call MAP_UTIL_ANALY(HeadAmount,0,CONST_d,SLOPE_d,CORR_d,
     &          obs_drawdown(1:HeadAmount),
     &          sim_drawdown(1:HeadAmount))

      
722   format(A,1XI3,4XA,F16.2,A,F12.2,4XA,F5.2,
     &      4XA3,E10.3,4XA3,E10.3,A1)
721   format(A,1XI3,4XA,F16.2,A,F12.2,4XA,F5.2,A)
      if(const>=0) then
        write(91,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope_d,'x+',const_d,'R<sup>2</sup>=',CORR_d**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(91,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope_d,'x',const_d,'R<sup>2</sup>=',CORR_d**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
723   format(A,E10.3,3(4XA,E10.3),A)
      write(91,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
	
      if(ihead>0 .and. kfltyp>=1) then
          do j=1,HeadAmount
	      write(91,'(f16.8,1X,f16.8)') obs_total_hdata(j),
     &              sim_total_hdata(j)
          enddo
      else
          do j=1,HeadAmount
	      write(91,'(f16.8,1X,f16.8)') obs_hdata(j,2),
     &              sim_hdata(j)
          enddo
      endif
      do j=1,HeadAmount
          write(92,'(f16.8,1X,f16.8)') obs_drawdown(j),
     &            sim_drawdown(j)
      enddo
	
      close(91)
      close(92)
      
      
990   continue      
      ! Printout Fluxx
      if(FluxxAmount==0) goto 991
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_fluxx.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Fluxx","Sim Fluxx"'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-100 -100'
          write(92,*) maxval(obs_fluxx(:))*1.5,
     *                maxval(obs_fluxx(:))*1.5
      else
        open(unit=92,file='O-scatterplot_fluxx.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(FluxxAmount,0,CONST,SLOPE,CORR,
     &          obs_fluxx,sim_fluxx)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,FluxxAmount
          write(92,'(f14.8,4X,f14.8)') obs_fluxx(j),
     &            sim_fluxx(j)
      enddo
      
      close(92)
      
      
991   continue      
      ! Printout Fluxy
      if(FluxyAmount==0) goto 992
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_fluxy.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Fluxy","Sim Fluxy"'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-100 -100'
          write(92,*) maxval(obs_fluxy(:))*1.5,
     *                maxval(obs_fluxy(:))*1.5
      else
        open(unit=92,file='O-scatterplot_fluxy.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(FluxyAmount,0,CONST,SLOPE,CORR,
     &          obs_fluxy,sim_fluxy)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,FluxyAmount
          write(92,'(f14.8,4X,f14.8)') obs_fluxy(j),
     &            sim_fluxy(j)
      enddo
      
      close(92)
      
      
992   continue      
      ! Printout Moisture
      if(MoistureAmount==0) goto 993
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_moisture.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Moisture","Sim Moisture"'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-1 -1'
          write(92,*) '2 2'
      else
        open(unit=92,file='O-scatterplot_moisture.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(MoistureAmount,0,CONST,SLOPE,CORR,
     &          obs_moisture,sim_moisture)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,MoistureAmount
          write(92,'(f14.8,4X,f14.8)') obs_moisture(j),
     &            sim_moisture(j)
      enddo
      
      close(92)
      
993   continue
      ! Printout Flux
      if(FluxAmount==0) goto 994
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_flux.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Flux","Sim Flux"'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-100 -100'
          write(92,*) maxval(obs_flux(:))*1.5,
     *                maxval(obs_flux(:))*1.5
      else
        open(unit=92,file='O-scatterplot_flux.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(FluxAmount,0,CONST,SLOPE,CORR,
     &          obs_flux,sim_flux)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,FluxAmount
          write(92,'(f14.8,4X,f14.8)') obs_flux(j),
     &            sim_flux(j)
      enddo
      
      close(92)
      
994   continue
      ! Printout Flux
      if(FluxallAmount==0) goto 995
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_fluxall.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Flux","Sim Flux"'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-100 -100'
          write(92,*) maxval(obs_fluxall(:))*1.5,
     *                maxval(obs_fluxall(:))*1.5
      else
        open(unit=92,file='O-scatterplot_fluxall.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(FluxallAmount,0,CONST,SLOPE,CORR,
     &          obs_fluxall,sim_fluxall)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,FluxallAmount
          write(92,'(f14.8,4X,f14.8)') obs_fluxall(j),
     &            sim_fluxall(j)
      enddo
      
      close(92)
      
995   continue
      ! Printout Concentration
      if(ConcAmount==0) goto 996
      if (niter<=1) then
          open(unit=92,file='O-scatterplot_conc.dat')
          write(92,*) 'Title = ""'
          write(92,'(A)') 'Variables="Obs Conc.","Sim Conc."'
          
          ! Printout 1:1 line.
          write(92,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(92,*) '1'
          write(92,*) '2'
          write(92,*) '-100 -100'
          write(92,*) maxval(obs_conc(:))*1.5,
     *                maxval(obs_conc(:))*1.5
      else
        open(unit=92,file='O-scatterplot_conc.dat',ACCESS='APPEND')
      endif
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(ConcAmount,0,CONST,SLOPE,CORR,
     &          obs_conc,sim_conc)
      
      if(const>=0) then
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      else
        write(92,721) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
      endif
      write(92,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      
      do j=1,ConcAmount
          write(92,'(f14.8,4X,f14.8)') obs_conc(j),
     &            sim_conc(j)
      enddo
      
      close(92)
      
996   continue
      return
      !================================================================================!
      ! Printout head scatter plot at each iteration.
      !================================================================================!
      end subroutine printout_h_scatter_plot
      
      
      subroutine printout_f_scatter_plot(niter,nmat,nnode,
     *estimated,flag,ntpump,pumpt,
     &restart_niter,ModDims23)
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
      integer ntpump,maxnd
      parameter (maxnd=20000)
      real*8 pumpt(maxnd),tmp_pumpt(maxnd+1)
      
      ! Estimate boundary head yuli 2017.10.16
      integer nnode_BCH,count
      
      ! Restart
      integer restart_niter
      
      integer ModDims23
      
      
      fflag=0
      if(flag==1) fflag=1
      sflag=0
      if(flag==2) sflag=1
      !aflag=0
      !if(flag==3) aflag=1
      !nflag=0
      !if(flag==4) nflag=1
      tsflag=0
      if(flag==5) tsflag=1
      !trflag=0
      !if(flag==6) trflag=1
      pflag=0
      if(flag==7) pflag=1
      dflag=0
      if(flag==8) dflag=1
      bchflag=0
      if(flag==9) bchflag=1
      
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
      if(tsflag==1) then
          do j=1,nmat
              read(91,*) tmp,tmp,tmp,tmp
          enddo
          do j=1,nmat
              read(91,*) tmp,tmp,tmp,tmp
          enddo
          do j=1,nmat
              read(91,*) tmp,tmp,truef(j),tmp
          enddo
          close(91)
      endif
      if(dflag==1) then
          do j=1,nmat
              read(91,*) truef(j),tmp,tmp,ln_truef(j)
              truef(j)=truef(j)/ln_truef(j)
          enddo
          close(91)
      endif
      if(pflag==1) then
        ! Same format as source.dat
        open(91,file="truepumping.dat")
        
        !read source and sink data
        read(91,*) nctimes
        if(nctimes==0) then
          close(91)
          return
        endif
        READ (91,*)
        READ (91,*) nsourc
        if(nsourc==0) then
          close(91)
          return
        endif
        
        ! Set reference pumping rate to be zero
        do j=1,nmat
          truef(j)=0
        enddo
        
        ! Pumpt start from zero
        tmp_pumpt(1)=0
        do j=1,ntpump
           tmp_pumpt(j+1)=pumpt(j)
        enddo
        
        do j=1,nsourc
      	read (91,*) TomoNcelsrc,TomoQcsrc,tmp,
     *     tomostarttime,tomoendtime!,tmp,tmp,tmp
        !TomoNcelsrc: Node number of source.
        !TomoQcsrc: Pumping rate, positive number means injection wells and negative values mean pumping wells.
        !tomostarttime: Start time of pumping.
        !tomoendtime: End time of pumping.
          
          ! Generate reference pumping rate
          do i=1,ntpump
            if(tmp_pumpt(i)>=tomostarttime .and. 
     &         tmp_pumpt(i+1)<=tomoendtime) then
              truef(nnode*(i-1)+TomoNcelsrc)=TomoQcsrc
            endif 
          enddo
        enddo
        
        close(91)
      endif
      if(bchflag==1) then
        ! Same format as time_vary_h_bc.dat
        open(91,file="trueBCH.dat")
        
        !read source and sink data
        read(91,*) nnode_BCH
        if(nnode_BCH==0) then
          close(91)
          return
        endif
        READ (91,*) ! ntBCH
        read(91,*) ! (pumpt(j),j=1,ntBCH)
        
        ! Set reference prescribed head to be zero
        do j=1,nmat
          !truef(j)=0
          truef(j)=-999
        enddo
        
        do j=1,nnode_BCH
      	read (91,*) TomoNcelsrc,(tmp_pumpt(i),i=1,ntpump)
          !TomoNcelsrc: Node number of source.
          
          ! Generate reference pumping rate
          do i=1,ntpump
              truef(nnode*(i-1)+TomoNcelsrc)=tmp_pumpt(i)
          enddo
        enddo
        
        close(91)
      endif
      
      ! Convert to nature log scale
      ln_truef(:) = log(truef(:))
      if(pflag/=1) then
        ln_estimated(:) = log(estimated(:))
      else
        ln_estimated(:) = 0
      endif
      
      ! Calculate L1 and L2
      L1 = 0
      L2 = 0
      L1_ln = 0
      L2_ln = 0
      
      std1 = 0
      std2 = 0
      std1_ln = 0
      std2_ln = 0
      
      ! Average
      avg1=0
      avg2=0
      avg1_ln=0
      avg2_ln=0
      count=0
      do j=1,nmat
          if(truef(j)>-999) then
              avg1=avg1+truef(j)
              avg2=avg2+estimated(j)
              avg1_ln=avg1_ln+ln_truef(j)
              avg2_ln=avg2_ln+ln_estimated(j)
              count=count+1
          endif
      enddo
      avg1 = avg1/count
      avg2 = avg2/count
      avg1_ln = avg1_ln/count
      avg2_ln = avg2_ln/count
      
      do j=1,nmat
          if(truef(j)>-999) then
          L1 = L1 + abs(truef(j) - estimated(j))
          L2 = L2 + (truef(j) - estimated(j))**2
          L1_ln = L1_ln + abs(ln_truef(j) - ln_estimated(j))
          L2_ln = L2_ln + (ln_truef(j) - ln_estimated(j))**2
          std1 = std1 + (truef(j) - avg1)**2
          std2 = std2 + (estimated(j) - avg2)**2
          std1_ln = std1_ln + (ln_truef(j) - avg1_ln)**2
          std2_ln = std2_ln + (ln_estimated(j) - avg2_ln)**2
          endif
      enddo
      L1 = L1/count
      L2 = L2/count
      L1_ln = L1_ln/count
      L2_ln = L2_ln/count
      
      L2_avg = (avg1-avg2)**2
      L2_ln_avg = (avg1_ln-avg2_ln)**2
      
      std1 = sqrt(std1/count)
      std2 = sqrt(std2/count)
      std1_ln = sqrt(std1_ln/count)
      std2_ln = sqrt(std2_ln/count)
      L2_std = (std1-std2)**2
      L2_ln_std = (std1_ln-std2_ln)**2
      
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      call MAP_UTIL_ANALY(nmat,0,CONST,SLOPE,CORR,
     &        truef(:),estimated(:))
      call MAP_UTIL_ANALY(nmat,0,CONST_ln,slope_ln,CORR_ln,
     &        ln_truef(:),ln_estimated(:))
      
      L2_cor = 2*std1*std2*(1-corr)
      L2_ln_cor = 2*std1_ln*std2_ln*(1-CORR_ln)
      
      if (niter<=1) then
          if(fflag==1) then
              open(unit=91,file='O-scatterplot_K.dat')
              open(unit=92,file='O-scatterplot_lnK.dat')
          endif
          if(sflag==1) then
              open(unit=91,file='O-scatterplot_Ss.dat')
              open(unit=92,file='O-scatterplot_lnSs.dat')
          endif
          if(tsflag==1) then
              open(unit=91,file='O-scatterplot_ts.dat')
              open(unit=92,file='O-scatterplot_lnts.dat')
          endif
          if(pflag==1) then
              open(unit=91,file='O-scatterplot_Q.dat')
              open(unit=92,file='O-scatterplot_lnQ.dat')
          endif
          if(dflag==1) then
              open(unit=91,file='O-scatterplot_D.dat')
              open(unit=92,file='O-scatterplot_lnD.dat')
          endif
          if(bchflag==1) then
              open(unit=91,file='O-scatterplot_bch.dat')
              open(unit=92,file='O-scatterplot_lnbch.dat')
          endif
          
          write(91,*) 'Title = ""'
          write(92,*) 'Title = ""'
          if(fflag==1) then
              write(91,'(A)') 'Variables="Reference K","Estimated K"'
              write(92,'(A)') 
     & 'Variables="Reference ln(K)","Estimated ln(K)"'
          endif
          if(sflag==1) then
              write(91,'(A)') 'Variables="Reference Ss","Estimated Ss"'
              write(92,'(A)') 
     & 'Variables="Reference ln(Ss)","Estimated ln(Ss)"'
          endif
          if(tsflag==1) then
              write(91,'(A)') 'Variables="Reference ts","Estimated ts"'
              write(92,'(A)') 
     & 'Variables="Reference ln(ts)","Estimated ln(ts)"'
          endif
          if(pflag==1) then
              write(91,'(A)') 'Variables="Reference Q","Estimated Q"'
              write(92,'(A)') 
     & 'Variables="Reference ln(Q)","Estimated ln(Q)"'
          endif
          if(dflag==1) then
              write(91,'(A)') 'Variables="Reference D","Estimated D"'
              write(92,'(A)') 
     & 'Variables="Reference ln(D)","Estimated ln(D)"'
          endif
          if(bchflag==1) then
              write(91,'(A)') 
     & 'Variables="Reference bch","Estimated bch"'
              write(92,'(A)') 
     & 'Variables="Reference ln(bch)","Estimated ln(bch)"'
          endif
          
          ! Printout 1:1 line.
          do j=91,92
          write(j,*) 'GEOMETRY T=LINE C=BLACK CS=GRID LT=0.1'
          write(j,*) '1'
          write(j,*) '2'
          write(j,*) '-200 -200'
          write(j,*) '200 200'
    !      write(j,*) minval(trueKs(:))*0.5,
    ! *                minval(trueKs(:))*0.5
    !      write(j,*) maxval(trueKs(:))*1.5,
    ! *                maxval(trueKs(:))*1.5
          enddo
      else
          if(fflag==1) then
            open(unit=91,file='O-scatterplot_K.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnK.dat',ACCESS='APPEND')
          endif
          if(sflag==1) then
            open(unit=91,file='O-scatterplot_Ss.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnSs.dat',ACCESS='APPEND')
          endif
          if(tsflag==1) then
            open(unit=91,file='O-scatterplot_ts.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnts.dat',ACCESS='APPEND')
          endif
          if(pflag==1) then
            open(unit=91,file='O-scatterplot_Q.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnQ.dat')
          endif
          if(dflag==1) then
            open(unit=91,file='O-scatterplot_D.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnD.dat',ACCESS='APPEND')
          endif
          if(bchflag==1) then
            open(unit=91,file='O-scatterplot_bch.dat',ACCESS='APPEND')
            open(unit=92,file='O-scatterplot_lnbch.dat')
          endif
      endif

722   format(A,1XI3,4XA,F10.2,A,F12.2,4XA,F5.2,A)
    ! &      4XA3,E10.3,4XA3,E10.3,A1)
      if(const>=0) then
        write(91,722) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x+',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
        write(92,722) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope_ln,'x+',CONST_ln,'R<sup>2</sup>=',CORR_ln**2,'"'
    ! &    'L1=',L1_ln,'L2=',L2_ln,'"'
      else
        write(91,722) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope,'x',const,'R<sup>2</sup>=',CORR**2,'"'
    ! &    'L1=',L1,'L2=',L2,'"'
        write(92,722) 'ZONE T= " iteration',niter+restart_niter,
     &    ' y=',slope_ln,'x',CONST_ln,'R<sup>2</sup>=',CORR_ln**2,'"'
    ! &    'L1=',L1_ln,'L2=',L2_ln,'"'
      endif
723   format(A,E10.3,3(4XA,E10.3),A)
      write(91,723) 'AUXDATA text= "L2=',L2,
     &    'L2<sub>avg</sub>=',L2_avg,
     &    'L2<sub>std</sub>=',L2_std,
     &    'L2<sub>cor</sub>=',L2_cor,'"'
      write(92,723) 'AUXDATA text= "L2=',L2_ln,
     &    'L2<sub>avg</sub>=',L2_ln_avg,
     &    'L2<sub>std</sub>=',L2_ln_std,
     &    'L2<sub>cor</sub>=',L2_ln_cor,'"'
      
	do j=1,nmat
          if(truef(j)>-999) then
              write(91,'(E12.5,2X,E12.5)') truef(j),estimated(j)
              !write(91,'(f20.8,2X,f20.8)') truef(j),estimated(j)
              write(92,'(f14.8,2X,f14.8)') ln_truef(j),ln_estimated(j)
          endif
	enddo
      close(91)
      close(92)
      
      ! Delete scatterplot_lnQ.dat
      if(pflag==1) then
        OPEN (92,FILE = 'O-scatterplot_lnQ.dat')
        close(92, status='delete')
      endif
      if(bchflag==1) then
        OPEN (92,FILE = 'O-scatterplot_lnbch.dat')
        close(92, status='delete')
      endif
      
      return
      !================================================================================!
      ! Printout K scatter plot at each iteration.
      !================================================================================!
      end subroutine printout_f_scatter_plot
!********************************************************************************!
!********************************************************************************! 
      ! Calculate linear regression line parameters
      ! including slope, intercept, and correlation coefficient R.
      ! Copy from http://www.msm.cam.ac.uk/map/utilities/subs/analy-b.html
      ! Materials Algorithms Project, University of Cambridge
      !
      !Input parameters:
      !J8 - integer
      !   J8 is the number of x,y pairs, with J8 <= 100.
      !J9 - integer
      !   The number of x,y pairs not included in the analysis. Only the first J8 - J9 pairs are included in the regression.
      !X - real array
      !   X has a dimension of 100, and contains values of the independent variable on the x-axis.
      !Y - real array
      !   Y has dimension 100, and contains values of the dependent variable on the y-axis.
      !Output parameters:
      !CONST - real
      !   CONST is the intercept on the y-axis of the best-fit line.
      !SLOPE - real
      !   SLOPE is the gradient of the best-fit line.
      !CORR - real
      !   CORR is the correlation coefficient R.
      SUBROUTINE MAP_UTIL_ANALY(J8,J9,CONST,SLOPE,CORR,X,Y)
          !DOUBLE PRECISION X(J8),Y(J8),AX,AY,AX2,AY2,AXY
          !DOUBLE PRECISION CONST,SLOPE,CORR
          real*8 X(J8),Y(J8),AX,AY,AX2,AY2,AXY
          real*8 CONST,SLOPE,CORR
          INTEGER I1,J8,J9,I
          
          integer count
          
          I1=J8
          J8=J8-J9
          AX=0.0D+00
          AY=0.0D+00
          AX2=0.0D+00
          AY2=0.0D+00
          AXY=0.0D+00
          
          count=0
          DO 1 I=1,J8
            if(x(i)>-999) then
              AX=AX+X(I)
              AY=AY+Y(I)
              AXY=AXY+X(I)*Y(I)
              AX2=AX2+X(I)*X(I)
              AY2=AY2+Y(I)*Y(I)
              
              count=count+1
            endif
1         CONTINUE
          
          CONST=(AY*AX2-AX*AXY)/(count*AX2-AX*AX)
          SLOPE=((count*AXY-AX*AY)/(count*AX2-AX*AX))
          CORR=(count*AXY-AX*AY)/(DSQRT((count*AX2-AX*AX)*
     &                              (count*AY2-AY*AY)))
          J8=I1
          
          RETURN
      END  SUBROUTINE MAP_UTIL_ANALY
!********************************************************************************!
!********************************************************************************! 
      
      subroutine well_tecplot(Nelsrc,Nsourc,Nodhead,Nhead,
     &              max_nsourc,x,y,Nnode,idhead,
     &              TomoNcelsrc,nctimes,mponly,ids)
      !================================================================================!
      ! Write well.dat into tecplot format ! Added by yu-li 2015.09.29
      !================================================================================! 
      IMPLICIT NONE
        
      real*8 x,y
	Integer Nelsrc,Nsourc(nctimes),Nodhead,Nhead,Nnode,idhead
	Integer max_nsourc,TomoNcelsrc,mponly,nctimes,ids
	dimension Nelsrc(max_nsourc),Nodhead(Nhead),x(Nnode),y(Nnode)
	dimension TomoNcelsrc(nctimes,max_nsourc)
	  
	Integer n,i,j,k
	Integer AlreadyPrintOutFlag,AlreadyPrintOutWell(1000)
	  
	  
	open(90,file='O-well.dat')
      
      write(90,'(A)') 'title="  "'           
      write(90,'(A)') 'Variables="x","y"'
      
      ! Pumping well
      if(ids .eq. 1) then
          write(90,'(A)') 'zone T= "Pumping well"'
          k=1
          AlreadyPrintOutWell(1:100)=-1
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
                    write(90,*) x(TomoNcelsrc(j,n)),y(TomoNcelsrc(j,n))
                 endif
                 AlreadyPrintOutFlag=0
              enddo 
          enddo
      endif
      
      ! Observation well
      if(idhead == 1) then
          write(90,'(A)') 'zone T= "Observation well"'
          do n=1,Nhead
              write(90,*) x(Nodhead(n)),y(Nodhead(n))
          enddo  
      endif 

      close(90)
      
      return
      !================================================================================!
      ! Write well.dat into tecplot format ! Added by yu-li 2015.09.29
      !================================================================================! 
      end subroutine well_tecplot
      
      
      subroutine well_tecplot_geometry_1(Nelsrc,Nsourc,Nodhead,Nhead,
     &              x,y,Nnode,idhead,
     &              ids,FileID)
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      IMPLICIT NONE
        
      real*8 x,y
	Integer Nelsrc,Nsourc,Nodhead,Nhead,Nnode,idhead
	Integer ids,FileID
	dimension Nelsrc(Nsourc),Nodhead(Nhead),x(Nnode),y(Nnode)
	  
	Integer n,j
	
      
      ! Observation well
      if(idhead == 1) then
          do n=1,Nhead
              write(FileID,'(A,F14.4,A3,F14.4)') 
     &'GEOMETRY T=circle C=black CS=GRID LT=0.1 FC=white X=',
     &x(Nodhead(n)),' Y=',y(Nodhead(n))
              if((maxval(x)-minval(x)) <= (maxval(y)-minval(y))) then
                  write(FileID,'(F14.4)') (maxval(x)-minval(x))/100
              else
                  write(FileID,'(F14.4)') (maxval(y)-minval(y))/100
              endif
          enddo  
      endif 
      
      ! Pumping well
      if(ids .eq. 1) then
          do n=1,Nsourc
              write(FileID,'(A,F14.4,A3,F14.4)') 
     &'GEOMETRY T=square C=black CS=GRID LT=0.1 FC=red X=',
     &x(Nelsrc(n)),' Y=',y(Nelsrc(n))
              if((maxval(x)-minval(x)) <= (maxval(y)-minval(y))) then
                  write(FileID,'(F14.4)') (maxval(x)-minval(x))/100
              else
                  write(FileID,'(F14.4)') (maxval(y)-minval(y))/100
              endif
          enddo  
      endif
      
      
      return
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      end subroutine well_tecplot_geometry_1
      
      
      subroutine well_tecplot_geometry(Nsourc,Nodhead,Nhead,
     &              max_nsourc,x,y,Nnode,max_nhead,
     &              TomoNcelsrc,nctimes,ids,FileID)
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      IMPLICIT NONE
        
      real*8 x,y
	Integer Nsourc(nctimes),Nodhead,Nhead,Nnode,max_nhead
	Integer max_nsourc,TomoNcelsrc,nctimes,ids,FileID
	dimension Nodhead(Nhead),x(Nnode),y(Nnode)
	dimension TomoNcelsrc(nctimes,max_nsourc)
	  
	Integer n,i,j,k
	Integer AlreadyPrintOutFlag,AlreadyPrintOutWell(1000)
	
      
      ! Observation well ! Obv wells are those in obwell.dat. 
      if(max_nhead > 0) then
          do n=1,Nhead
              write(FileID,'(A,F14.4,A3,F14.4)') 
     &'GEOMETRY T=circle C=black CS=GRID LT=0.1 FC=white X=',
     &x(Nodhead(n)),' Y=',y(Nodhead(n))
              if((maxval(x)-minval(x)) <= (maxval(y)-minval(y))) then
                  write(FileID,'(F14.4)') (maxval(x)-minval(x))/100
              else
                  write(FileID,'(F14.4)') (maxval(y)-minval(y))/100
              endif
          enddo  
      endif 
      
      ! Pumping well
      if(ids .eq. 1) then
          k=1
          AlreadyPrintOutWell(1:100)=-1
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
                    write(FileID,'(A,F14.4,A3,F14.4)') 
     &'GEOMETRY T=square C=red CS=GRID LT=0.8 FC=red X=',
     &x(TomoNcelsrc(j,n)),' Y=',y(TomoNcelsrc(j,n))
                 if((maxval(x)-minval(x)) <= (maxval(y)-minval(y))) then
                       write(FileID,'(F14.4)') (maxval(x)-minval(x))/500
                    else
                       write(FileID,'(F14.4)') (maxval(y)-minval(y))/500
                    endif
                 endif
                 AlreadyPrintOutFlag=0
              enddo 
          enddo
      endif
      
      
      return
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      end subroutine well_tecplot_geometry
      
      
      subroutine harddata_tecplot_geometry(lfdata,MatCenter,nfdata,Nmat,
     &              FileID)
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      IMPLICIT NONE
      
      INTEGER maxnd
      parameter(maxnd=20000)
      
      integer lfdata(maxnd),nfdata,nmat
      real*8 MatCenter(Nmat,4)
	Integer FileID
      
	Integer n
      real*8 x(Nmat,1),y(Nmat,1)
	
      
      x(:,1) = MatCenter(:,2)
      y(:,1) = MatCenter(:,3)
      ! Measurement ! Measurementss are those in hard.dat.
      do n=1,nfdata
          write(FileID,'(A,F14.4,A3,F14.4)') 
     &'GEOMETRY T=square C=black CS=GRID LT=0.1 FC=white X=',
     &MatCenter(lfdata(n),2),' Y=',MatCenter(lfdata(n),3)
          if((maxval(x)-minval(x)) <= (maxval(y)-minval(y))) then
               write(FileID,'(F14.4)') (maxval(x)-minval(x))/100
          else
               write(FileID,'(F14.4)') (maxval(y)-minval(y))/100
          endif
      enddo  
      
            
      return
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      end subroutine harddata_tecplot_geometry
      
      
      subroutine printout_FwdObs_Stress(kct,kprob,Nhead,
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
      character*20 nstr
      
      real*8 obvdata(Nhead,numt)
      
      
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
      
      
      write(nstr,*) kct
      
      ! Printout FwdObs-Stress#.dat
      OPEN (49,FILE = "O-FwdObs-Stress"//trim(adjustl(nstr))//".dat",
     &  STATUS =  'UNKNOWN')
          WRITE (49,'(A,I4,A)') 'TITLE = "Stress # ',kct,'"'
          IF ( Kprob==3 .OR. Kprob==4 ) THEN
              write(49,'(A)')'VARIABLES = "Time","Pressure Head",
     &"Total Head","Moisture","Fluxx","Fluxy","Concentration"'
          else
              write(49,'(A)')'VARIABLES = "Time","Pressure Head",
     &"Total Head","Moisture","Fluxx","Fluxy","Concentration"'
          endif
      
          do i=1,nhead
            write(49,'(A,A10,A1)')'ZONE T="',
     & observationame(i),'"'
    !        write(49,'(A,A10,A3,E14.6,A3,E14.6,A3)')'ZONE T="',
    ! & observationame(i),'(X=',x(nodhead(i)),' Y=',
    ! & y(nodhead(i)),')"'
            IF ( Kprob==3 .OR. Kprob==4 ) THEN 
                do j=1,count
                    write(49,99004) obvtime(j),obvhead_pressure(i,j),
     &  obvhead_total(i,j),obvmoisture(i,j),obvfx(i,j),obvfy(i,j),
     &  obvconc(i,j)
                enddo                    
            else
                do j=1,count
                    write(49,99004) obvtime(j),obvhead_pressure(i,j),
     &        obvhead_total(i,j),obvmoisture(i,j),obvfx(i,j),obvfy(i,j),
     &  0.0
                enddo                
            endif
          enddo
          close(49)
          
          
      return
99004  FORMAT (<7*Nhead+1>E25.15)
99005  FORMAT (<6*Nhead+1>E25.15)
      !================================================================================!
	! End of printout_FwdObs_Stress                                                  !
	!================================================================================!
      End subroutine printout_FwdObs_Stress
      
      
      SUBROUTINE printout_node_contour(nnode,nelem,maxnhwdata,NodMat,
     &x,y,Jph_node,fortime,notime,FileID,VariableName)
      IMPLICIT NONE
      !================================================================================!
      ! Printout sensitivity countour map based on node.                               !
      !================================================================================!
      INTEGER nnode,nelem,maxnhwdata,Nodmat(Nelem,9),notime
      integer FileID
      REAL*8 x(nnode),y(nnode),Jph_node(nnode,notime)
      real*8 fortime(maxnhwdata)
      character*20 VariableName
      
      integer i,k,n
      
      
      do i=1,notime
          if(i==1) then
            write(FileID,'(A)') 'title="  "'
            write(FileID,'(A,A,A)') 
     &      'Variables="x","y","',trim(adjustl(VariableName)),'"'
            write(FileID,'(A,3XF10.5,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " time = ',fortime(i),'" n=',
     &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral'
          else
              write(FileID,'(A,3XF10.5,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " time = ',fortime(i),'" n=',
    ! &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,d=(feconnect)'
     & nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,',
     &'varsharelist = ([1-2]=1), connectivitysharezone = 1'
          endif
          
          if(i==1) then
            do n=1,nnode
              write(FileID,*) x(n),y(n),Jph_node(n,i)
            enddo
          else
            do n=1,nnode
              write(FileID,*) Jph_node(n,i)
            enddo
          endif
      
          if(i==1) then
            DO n=1,nelem
              WRITE (FileID,*) (NodMat(n,k),k = 1,4)
            ENDDO
          endif
      enddo
 
      RETURN
      !================================================================================!
      ! Printout sensitivity countour map based on node.                               !
      !================================================================================!
      ENDSUBROUTINE printout_node_contour
      
      
      SUBROUTINE printout_node_contour_3d(nnode,nelem,maxnhwdata,
     &NodMat,x,y,Jph_node,timehdata,maxnhwdaet,nob,obwell_number,
     &notime,ntpump,pumpt,FileID,VariableName)
      IMPLICIT NONE
      !================================================================================!
      ! Printout sensitivity countour map based on node.                               !
      !================================================================================!
      INTEGER nnode,nelem,maxnhwdata,Nodmat(Nelem,9),notime
      integer FileID
      REAL*8 x(nnode),y(nnode),Jph_node(nnode*ntpump,notime)
      real*8 timeHdata(maxnhwdata)
      integer maxnhwdaet,nob(maxnhwdaet,1499),obwell_number
      integer ntpump
      real*8 pumpt(ntpump)
      character*20 VariableName
      
      integer i,j,k,m,n
      
      
      do i=1,notime
          if(i==1) then
            write(FileID,'(A)') 'title="  "'
            write(FileID,'(A,A,A)') 
     &      'Variables="x","y","time","',trim(adjustl(VariableName)),'"'
            write(FileID,'(A,3XF10.5,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " time = ',timeHdata(nob(obwell_number,i)),'" n=',
     &nnode*ntpump,', e=',nelem*(ntpump-1),' , f=fepoint, et=brick'
          else
              write(FileID,'(A,3XF10.5,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " time = ',timeHdata(nob(obwell_number,i)),'" n=',
     &nnode*ntpump,', e=',nelem*(ntpump-1),
    ! &' , f=fepoint, et=brick,d=(feconnect)'
     & ' , f=fepoint, et=brick,',
     & 'varsharelist = ([1-3]=1), connectivitysharezone = 1'
          endif
          
          if(i==1) then
        do j=1,ntpump
          do n=1,nnode
            m=(j-1)*nnode+n
            write(FileID,'(4(2XF13.6))')
            !write(FileID,'(3(2XF13.6),2XE15.5)')
     &            x(n),y(n),pumpt(j),Jph_node(m,i)
          enddo
        enddo
          else
        do j=1,ntpump
          do n=1,nnode
            m=(j-1)*nnode+n
            write(FileID,'(2XF13.6)') Jph_node(m,i)
          enddo
        enddo
          endif
      
        if(i==1) then
          do j=1,(ntpump-1)
            DO n=1,nelem
              WRITE (FileID,'(8(2XI5))') 
     &            (NodMat(n,k)+(j-1)*nnode,k = 1,4),
     &            (NodMat(n,k)+j*nnode,k = 1,4)
            ENDDO
          enddo
        endif
      enddo
 
      RETURN
      !================================================================================!
      ! Printout sensitivity countour map based on node.                               !
      !================================================================================!
      ENDSUBROUTINE printout_node_contour_3d


      SUBROUTINE writeres_node(niter,nnode,nelem,NodMat,x,y,est,
     &Rppr_node,nnode_pump,node_to_be_est_pump,Rppr_size,FileID,
     &restart_niter)
      IMPLICIT NONE
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      INTEGER niter,nnode,nelem,Nodmat(Nelem,9)
      integer FileID,nnode_pump,node_to_be_est_pump(nnode_pump)
      REAL*8 x(nnode),y(nnode),est(nnode)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      
      integer k,n
      real*8 tmp_Rppr(nnode)
      logical found
      
      ! Restart
      integer restart_niter
      
      
      if(niter<=1) then
          write(FileID,'(A)') 'title="  "'
          write(FileID,'(A)') 'Variables="x","y","p","Rppr"'
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
    ! &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,d=(feconnect)'
     & nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,',
     & 'varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      do n=1,nnode
          tmp_Rppr(n)=0
      enddo
      do n=1,nnode_pump
          tmp_Rppr(node_to_be_est_pump(n)) = Rppr_node(n*(n+1)/2) 
      enddo
      
    !  ! Insert value to the node next to the boundary node.
    !  call bch_nearby_node_adjust(nelem,nodmat,kode,nnode,
    ! & 1,1,tmp_Rppr)
          
      if(niter<=1) then
        do n=1,nnode
          write(FileID,'(4(2XF13.6))') 
     &          x(n),y(n),est(n),tmp_Rppr(n)
        enddo
      else
        do n=1,nnode
          write(FileID,'(2(2XF13.6))') est(n),tmp_Rppr(n)
        enddo
      endif
      
      if(niter<=1) then
          DO n=1,nelem
            WRITE (FileID,'(4(2XI5))') (NodMat(n,k),k = 1,4)
          ENDDO
      endif
      
      
      RETURN
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      ENDSUBROUTINE writeres_node
      SUBROUTINE writeres_node2(niter,nnode,nelem,NodMat,x,y,est,
     &Rppr_dia,nnode_pump,node_to_be_est_pump,FileID,
     &restart_niter)
      IMPLICIT NONE
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      INTEGER niter,nnode,nelem,Nodmat(Nelem,9)
      integer FileID,nnode_pump,node_to_be_est_pump(nnode_pump)
      REAL*8 x(nnode),y(nnode),est(nnode)
      real*8 Rppr_dia(nnode_pump)
      
      integer k,n
      real*8 tmp_Rppr(nnode)
      logical found
      
      ! Restart
      integer restart_niter
      
      
      if(niter<=1) then
          write(FileID,'(A)') 'title="  "'
          write(FileID,'(A)') 'Variables="x","y","p","Rppr"'
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
    ! &nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,d=(feconnect)'
     & nnode,', e=',nelem,' , f=fepoint, et=quadrilateral,',
     & 'varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      do n=1,nnode
          tmp_Rppr(n)=0
      enddo
      do n=1,nnode_pump
          tmp_Rppr(node_to_be_est_pump(n)) = Rppr_dia(n) 
      enddo
      
    !  ! Insert value to the node next to the boundary node.
    !  call bch_nearby_node_adjust(nelem,nodmat,kode,nnode,
    ! & 1,1,tmp_Rppr)
          
      if(niter<=1) then
        do n=1,nnode
          write(FileID,'(4(2XF13.6))') 
     &          x(n),y(n),est(n),tmp_Rppr(n)
        enddo
      else
        do n=1,nnode
          write(FileID,'(2(2XF13.6))') est(n),tmp_Rppr(n)
        enddo
      endif
      
      if(niter<=1) then
          DO n=1,nelem
            WRITE (FileID,'(4(2XI5))') (NodMat(n,k),k = 1,4)
          ENDDO
      endif
      
      
      RETURN
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      ENDSUBROUTINE


      SUBROUTINE writeres_node_3d(niter,nnode,nelem,NodMat,x,y,est,
     &Rppr_node,Rppr_size,ntpump,pumpt,nnode_pump,node_to_be_est_pump,
     &FileID,restart_niter)
      IMPLICIT NONE
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      INTEGER niter,nnode,nelem,Nodmat(Nelem,9)
      integer FileID,nnode_pump,node_to_be_est_pump(nnode_pump)
      REAL*8 x(nnode),y(nnode),est(nnode*ntpump)
      integer*8 Rppr_size
      real*8 Rppr_node(Rppr_size)
      integer ntpump
      real*8 pumpt(ntpump)
      
      integer i,k,n,m
      real*8 tmp_Rppr(nnode*ntpump)
      
      ! Restart
      integer restart_niter
      
      if(niter<=1) then
          write(FileID,'(A)') 'title="  "'
          write(FileID,'(A)') 'Variables="x","y","time","p","Rppr"'
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode*ntpump,', e=',nelem*(ntpump-1),
     &' , f=fepoint, et=brick'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA,A)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &nnode*ntpump,', e=',nelem*(ntpump-1),
    ! &' , f=fepoint, et=brick,d=(feconnect)'
     & ' , f=fepoint, et=brick,',
     & 'varsharelist = ([1-3]=1), connectivitysharezone = 1'
      endif
      
      do n=1,nnode*ntpump
          tmp_Rppr(n)=0
      enddo
      do i=1,ntpump
        do n=1,nnode_pump
          m=(i-1)*nnode+node_to_be_est_pump(n)
          k=(i-1)*nnode_pump+n
          tmp_Rppr(m) = Rppr_node(k*(k+1)/2) 
        enddo
      enddo
      if(niter<=1) then
        do i=1,ntpump
          do n=1,nnode
            m=(i-1)*nnode+n
            write(FileID,'(5(2XF13.6))') 
     &            x(n),y(n),pumpt(i),est(m),tmp_Rppr(m)
          enddo
        enddo
      else
        do i=1,ntpump
          do n=1,nnode
            m=(i-1)*nnode+n
            write(FileID,'(2(2XF13.6))') est(m),tmp_Rppr(m)
          enddo
        enddo
      endif
      
      if(niter<=1) then
        do i=1,(ntpump-1)
          DO n=1,nelem
            WRITE (FileID,'(8(2XI5))') 
     &            (NodMat(n,k)+(i-1)*nnode,k = 1,4),
     &            (NodMat(n,k)+i*nnode,k = 1,4)
          ENDDO
        enddo
      endif
      
      
      RETURN
      !================================================================================!
      ! Printout estimated field countour map based on node.                           !
      !================================================================================!
      ENDSUBROUTINE writeres_node_3d


      subroutine well_tecplot_geometry_3d(Nsourc,Nodhead,Nhead,
     &              max_nsourc,x,y,Nnode,max_nhead,
     &              TomoNcelsrc,nctimes,tmax,ids,FileID)
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29         !
      !================================================================================! 
      IMPLICIT NONE
        
      real*8 x,y,tmax
	Integer Nsourc(nctimes),Nodhead,Nhead,Nnode,max_nhead
	Integer max_nsourc,TomoNcelsrc,nctimes,ids,FileID
	dimension Nodhead(Nhead),x(Nnode),y(Nnode)
	dimension TomoNcelsrc(nctimes,max_nsourc)
	  
	Integer n,i,j,k
	Integer AlreadyPrintOutFlag,AlreadyPrintOutWell(1000)
	
      
      ! Observation well ! Obv wells are those in obwell.dat. 
      if(max_nhead > 0) then
          do n=1,Nhead
              write(FileID,*) 
     &'GEOMETRY T=line3D C=black CS=GRID3D LT=0.8 FC=black'
              write(FileID,*) '1'
              write(FileID,*) '2'
              write(FileID,*) x(Nodhead(n)),y(Nodhead(n)),'0'
              write(FileID,*) x(Nodhead(n)),y(Nodhead(n)),tmax
          enddo  
      endif 
      
      ! Pumping well
      if(ids .eq. 1) then
          k=1
          AlreadyPrintOutWell(1:100)=-1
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
                    write(FileID,*) 
     &'GEOMETRY T=line3D C=red CS=GRID3D LT=0.8 FC=red'
                    write(FileID,*) '1'
                    write(FileID,*) '2'
                    write(FileID,*) 
     &x(TomoNcelsrc(j,n)),y(TomoNcelsrc(j,n)),'0'
                    write(FileID,*) 
     &x(TomoNcelsrc(j,n)),y(TomoNcelsrc(j,n)),tmax
                 endif
                 AlreadyPrintOutFlag=0
              enddo 
          enddo
      endif
      
      
      return
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29         !
      !================================================================================! 
      end subroutine well_tecplot_geometry_3d
      
      
      subroutine well_tecplot_geometry_1_3d(Nelsrc,Nsourc,Nodhead,Nhead,
     &              x,y,Nnode,idhead,
     &              tmax,ids,FileID)
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      IMPLICIT NONE
        
      real*8 x,y,tmax
	Integer Nelsrc,Nsourc,Nodhead,Nhead,Nnode,idhead
	Integer ids,FileID
	dimension Nelsrc(Nsourc),Nodhead(Nhead),x(Nnode),y(Nnode)
	  
	Integer n,j
	
      
      ! Observation well
      if(idhead == 1) then
          do n=1,Nhead
              write(FileID,'(A)') 
     &'GEOMETRY T=line3D C=black CS=GRID3D LT=0.8 FC=black'
              write(FileID,*) '1'
              write(FileID,*) '2'
              write(FileID,*) x(Nodhead(n)),y(Nodhead(n)),'0'
              write(FileID,*) x(Nodhead(n)),y(Nodhead(n)),tmax
          enddo  
      endif 
      
      ! Pumping well
      if(ids .eq. 1) then
          do n=1,Nsourc
              write(FileID,'(A)') 
     &'GEOMETRY T=line3D C=red CS=GRID3D LT=0.8 FC=red'
              write(FileID,*) '1'
                    write(FileID,*) '2'
                    write(FileID,*) x(Nelsrc(n)),y(Nelsrc(n)),'0'
                    write(FileID,*) x(Nelsrc(n)),y(Nelsrc(n)),tmax
          enddo  
      endif
      
      
      return
      !================================================================================!
      ! Write tecplot format geometry into the file! Added by yu-li 2015.09.29
      !================================================================================! 
      end subroutine well_tecplot_geometry_1_3d
      
      subroutine writeres_zone(x,y,nodmat,Estf,
     *nelem,nnode,kct,isize,Rffr,Rssr,
     *sflag,fflag,ests,filefout,filesout,filesample,
     *hdatait,hdata,maxnhwdata,ihead,kflty,
     *pis,niter,nmat,NNodeMat,NodMatMat,restart_niter)
      
	USE material
	 IMPLICIT NONE
	integer i,j,k,n,kct,nelem,nnode,nx,ny,xnc,ync
	
	CHARACTER*64 filefout,filesample,filesout
      integer Nodmat(Nelem,9),maxnhwdata,ihead,kflty
!      integer inde(nelem*(nelem+1)/2)
      real*8 x(nnode),y(nnode)
	
	integer fflag,sflag 
	real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 x1,y1,y2
	logical pis
	integer niter
	real*8 sum,average,tmp ! yu-li corrected for distributed initial guess 2015.11.16
      
      integer nmat
      integer*8 isize
      real*8 Rffr(isize),Rssr(isize)
	real*8 Estf(nmat),ests(nmat)
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      ! Restart
      integer restart_niter
      
      
      call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
     
!	FIND NUMBER OF ELEMENT IN EACH DIRECTION
!	ONLY USED FOR REGULAR NODE COORDINATE 
      if(pis) then ! if pis=true
	open(48,file=filesample)

	do j=1,maxnhwdata
	  if(ihead>0 .and. kflty>=1) then
	    !write(48,'(f13.5," p")') hdatait(j)+y(hdata(j,1))	
          write(48,*) hdatait(j)+y(hdata(j,1))
	  else
	    !write(48,'(f13.5," p")') hdatait(j)
	    write(48,*) hdatait(j)	
	  endif
      enddo
      close(48)
      endif
      

	 if(fflag == 1)then
            if(kct==1) then
                open(unit=61,file=filefout,STATUS = 'unknown')
                write(61,'(A)') 'title="  "'           
                write(61,'(A)') 
     &  'Variables="x","y","Pert. ln(K)","Var. ln(K)","K"'
                write(61,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',NNodeMat,', e=',
     &  nmat,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
            else
                open(unit=61,file=filefout,ACCESS='APPEND')
                write(61,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',NNodeMat,', e=',
     &  nmat,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1'
            endif
	   
         if(kct==1) then
           do n=1,NNodeMat
              write(61,*) X(material_node_number(n,1))
           enddo    
           do n=1,NNodeMat
              write(61,*) Y(material_node_number(n,1))
           enddo
         endif
         
         ! yu-li corrected for distributed initial guess 2015.11.16 start
         sum = 0
         do n=1,nmat
              !tmp=log(satk_MatGrid(1,n))-0.5*Rffr(n*(n+1)/2)
              tmp=log(satk_MatGrid(1,n))
              sum = sum + tmp
         enddo
         average = sum / nmat
         ! yu-li corrected for distributed initial guess 2015.11.16 end
             
         do n=1,nmat
              !write(61,*)estf(n) ! yu-li corrected for distributed initial guess 2015.11.16
              !tmp=log(satk_MatGrid(1,n))-0.5*Rffr(n*(n+1)/2)
              tmp=log(satk_MatGrid(1,n))
              write(61,*)tmp - average ! yu-li corrected for distributed initial guess 2015.11.16
         enddo    
         do n=1,nmat
              write(61,*)Rffr(n*(n+1)/2)
         enddo    
         do n=1,nmat
              write(61,*)satk_MatGrid(1,n)
         enddo     
         if(kct==1) then
             DO n = 1 , nmat
              WRITE (61,*) (NodMatMat_tecplot(n,k),k = 1,4)
             ENDDO
         endif     
         close(61)
       endif


	 if(sflag == 1)then    
            if(kct==1) then
                open(unit=61,file=filesout,STATUS = 'unknown')
                write(61,'(A)') 'title="  "'
                write(61,'(A)') 
     &'Variables="x","y","Pert. ln(S)","Var. ln(S)","Ss"'
                write(61,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &NNodeMat,', e=',nmat,' , datapacking=
     &block,zonetype=fequadrilateral,varlocation=([3-5]=cellcentered)'
            else
                open(unit=61,file=filesout,ACCESS='APPEND')
                write(61,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     &NNodeMat,', e=',nmat,' , datapacking=
     &block,zonetype=fequadrilateral,varlocation=([3-5]=cellcentered),
    ! & ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1'
            endif	
	   
         if(kct==1) then
           do n=1,NNodeMat
              write(61,*) X(material_node_number(n,1))
           enddo    
           do n=1,NNodeMat
              write(61,*) Y(material_node_number(n,1))
           enddo
         endif
         
         ! yu-li corrected for distributed initial guess 2015.11.16 start
         sum = 0
         do n=1,nmat
              !tmp=log(ss_MatGrid(n))-0.5*Rssr(n*(n+1)/2)
              tmp=log(ss_MatGrid(n))
              sum = sum + tmp
         enddo
         average = sum / nmat
         ! yu-li corrected for distributed initial guess 2015.11.16 end
              
         do n=1,nmat
              !write(61,*)ests(n) ! yu-li corrected for distributed initial guess 2015.11.16
              !tmp=log(ss_MatGrid(n))-0.5*Rssr(n*(n+1)/2)
              tmp=log(ss_MatGrid(n))
              write(61,*)tmp - average ! yu-li corrected for distributed initial guess 2015.11.16
         enddo      
         do n=1,nmat
              write(61,*)Rssr(n*(n+1)/2)
         enddo     
         do n=1,nmat
              write(61,*)ss_MatGrid(n)
         enddo    
         if(kct==1) then
           DO n = 1 , nmat
             WRITE (61,*) (NodMatMat_tecplot(n,k),k = 1,4)
           ENDDO
         endif     
         close(61)
       endif     


	return
	endsubroutine writeres_zone
!********************************************************************************!
!********************************************************************************! 
      ! Printout estimated field based on material element.
      subroutine writeres_zone2(x,y,nodmat,nelem,nnode,
     * nmat,NNodeMat,NodMatMat,niter,restart_niter,FileID,HomoFlag,
     * Estf,Rffr_dia)
      
      IMPLICIT NONE
	integer i,j,k,n,nelem,nnode,FileID,HomoFlag
	
      integer Nodmat(Nelem,9)
      real*8 x(nnode),y(nnode)
	
	integer niter
	real*8 sum,average,tmp ! yu-li corrected for distributed initial guess 2015.11.16
      
      integer nmat
      !integer*8 isize
      real*8 Rffr_dia(nmat)
	real*8 Estf(nmat)
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      ! Restart
      integer restart_niter
      
      
      call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
      
      if(niter==1) then
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',NNodeMat,', e=',
     &  nmat,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered)'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',NNodeMat,', e=',
     &  nmat,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3-5]=cellcentered),
    ! &  ,d=(feconnect)'
     & varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      if(niter==1) then
        do n=1,NNodeMat
          write(FileID,*) X(material_node_number(n,1))
        enddo    
        do n=1,NNodeMat
          write(FileID,*) Y(material_node_number(n,1))
        enddo
      endif
         
      if(HomoFlag/=1) then
          ! yu-li corrected for distributed initial guess 2015.11.16 start
          sum = 0
          do n=1,nmat
               !tmp=log(Estf(n))-0.5*Rffr_dia(n)
               tmp=log(Estf(n))
               sum = sum + tmp
          enddo
          average = sum / nmat
          ! yu-li corrected for distributed initial guess 2015.11.16 end
      
          do n=1,nmat
              !write(61,*)estf(n) ! yu-li corrected for distributed initial guess 2015.11.16
              !tmp=log(Estf(n))-0.5*Rffr_dia(n)
              tmp=log(Estf(n))
              write(FileID,*) tmp - average ! yu-li corrected for distributed initial guess 2015.11.16
          enddo
          do n=1,nmat
              write(FileID,*) Rffr_dia(n)
          enddo
          do n=1,nmat
              write(FileID,*) Estf(n)
          enddo 
      else ! Effective field (assume to be homogeneous)
          sum = 0
          do n=1,nmat
               k=NodMatMat(n,5)
               !tmp=log(Estf(k))-0.5*Rffr_dia(k)
               tmp=log(Estf(k))
               sum = sum + tmp
          enddo
          average = sum / nmat
          
          do n=1,nmat
              k=NodMatMat(n,5)
              !tmp=log(Estf(k))-0.5*Rffr_dia(k)
              tmp=log(Estf(k))
              write(FileID,*) tmp - average
          enddo
          do n=1,nmat
              k=NodMatMat(n,5)
              write(FileID,*) Rffr_dia(k)
          enddo
          do n=1,nmat
              k=NodMatMat(n,5)
              write(FileID,*) Estf(k)
          enddo 
      endif
      
      if(niter==1) then
          DO n = 1 , nmat
           WRITE (FileID,*) (NodMatMat_tecplot(n,k),k = 1,4)
          ENDDO
      endif     
      
      
	return
	endsubroutine writeres_zone2
!********************************************************************************!
!********************************************************************************! 
      ! Printout Rff matrix.
      subroutine writeres_zone3(x,y,nodmat,nelem,nnode,
     * nmat,NNodeMat,NodMatMat,niter,restart_niter,FileID,HomoFlag,
     * Rffr,isize)
      
      IMPLICIT NONE
	integer i,j,k,n,nelem,nnode,FileID,HomoFlag
	
      integer Nodmat(Nelem,9)
      real*8 x(nnode),y(nnode)
	
	integer niter
	real*8 sum,average ! yu-li corrected for distributed initial guess 2015.11.16
      
      integer nmat
      integer*8 isize
      real*8 Rffr(isize)
      
      Integer NNodeMat,NodMatMat(nmat,9)
	integer material_node_number(nnode,1),NodMatMat_tecplot(nmat,4)
      
      ! Restart
      integer restart_niter
      
      real*8 max_h,min_h
      
      
      call Convert_MaterialGrid_nodal_element_to_tecplot_format(
     & nodmatmat,nmat,nnode,NNodeMat,
     & material_node_number,NodMatMat_tecplot)
     
      if(niter==0) then
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)') 
     &'zone T= " iteration',niter+restart_niter,'" n=',
     & (nmat+1)*(nmat+1),', e=',
     &  nmat*nmat,', datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered)'
      else
          write(FileID,'(A,3XI4,3XA,3XI,3XA,3XI,3XA)')
     &'zone T= " iteration ',niter+restart_niter,'" n=',
     & (nmat+1)*(nmat+1),', e=',
     &  nmat*nmat,' , datapacking=
     &  block,zonetype=fequadrilateral,
     &  varlocation=([3]=cellcentered),
     & varsharelist = ([1-2]=1), connectivitysharezone = 1'
      endif
      
      !if(niter==0) then
      !  do n=1,NNodeMat
      !    write(FileID,*) X(material_node_number(n,1))
      !  enddo    
      !  do n=1,NNodeMat
      !    write(FileID,*) Y(material_node_number(n,1))
      !  enddo
      !endif
         
      if(HomoFlag/=1) then
          max_h=maxval(Rffr)
          min_h=minval(Rffr)
        do k=1,nmat
          do n=k,1,-1
              write(FileID,*) (Rffr(k*(k+1)/2-n+1)-min_h)/(max_h-min_h)
          enddo
          do n=k,nmat-1
              write(FileID,*) (Rffr(n*(n+1)/2+k)-min_h)/(max_h-min_h)
          enddo    
        enddo
      endif
      
      !if(niter==0) then
      !    DO n = 1 , nmat
      !     WRITE (FileID,*) (NodMatMat_tecplot(n,k),k = 1,4)
      !    ENDDO
      !endif     
      
      
	return
      endsubroutine writeres_zone3
!********************************************************************************!
!********************************************************************************! 
      ! Printout mean value
      subroutine printout_mean(Homoflag,niter,restart_niter,
     & nmat,isize,fflag,Rffr_dia,sflag,Rssr_dia,aflag,Raar_dia,
     & nflag,Rnnr_dia,tsflag,Rtstsr_dia,trflag,Rtrtrr_dia,
     & pflag,nnode,nnode_pump,ntpump,p_node,Rppr_dia)
      
      use material
      implicit none
      
      integer Homoflag,niter,restart_niter,nmat
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      integer*8 isize
      real*8 Rffr_dia(nmat),Rssr_dia(nmat),Raar_dia(nmat),
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
      integer pflag,nnode,ntpump,nnode_pump
      real*8 p_node(nnode*ntpump),Rppr_dia(nnode_pump*ntpump)
      
      integer i
      real*8 em,em2
      
      if(niter==0) then
          open(unit=98,file='O-mean.dat')
          write(98,*) 'Title=""'
          write(98,'(a)',advance='no') 'Variables='
	    write(98,'(20a)',advance='no') '"iter.",',
     &    '"K",','"Var_ln(K)",',
     &    '"Ss",','"Var_ln(Ss)",',
     &    '"p",','"Var_ln(p)"',
     &    '"a",','"Var_ln(a)"',
     &    '"n",','"Var_ln(n)"',
     &    '"ts",','"Var_ln(ts)"',
     &    '"tr",','"Var_ln(tr)"'
          write(98,*)
          write(98,*) 'Zone T=""'
          close(98)
      else
		open(unit=98,file='O-mean.dat',ACCESS='APPEND')
          if(Homoflag==1) then
              ! Printout mean and Rffr for each zone
              write(98,'(I4)',advance='no') (niter+restart_niter)
              
              em=0
              em2=0
              if(fflag==1) then
                  em=satk_matgrid(1,1)
                  em2=Rffr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(sflag==1) then
                  em=Ss_matgrid(1)
                  em2=Rssr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(pflag==1) then
                  em=p_node(1)
                  em2=Rppr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(aflag==1) then
                  em=ALPHAK_matgrid(1,1)
                  em2=Raar_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(nflag==1) then
                  if(idm_matgrid(1)==1) then
                    em=ALPHAT_matgrid(1)
                  else
                    em=BETAK_matgrid(1,1)
                  endif
                  em2=Rnnr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(tsflag==1) then
                  em=WCS_matgrid(1)
                  em2=Rtstsr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(trflag==1) then
                  em=WCR_matgrid(1)
                  em2=Rtrtrr_dia(1)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
          else
              ! Printout spatial mean and mean Rffr
              write(98,'(I4)',advance='no') (niter+restart_niter)
              
              em=0
              em2=0
              if(fflag==1) call mean_zone_fft(em,1,nmat,Rffr_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(sflag==1) call mean_zone_fft(em,2,nmat,Rssr_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(pflag==1) then
		        em = 0.
                  do i=1,nnode*ntpump
                      em = em + p_node(i)
                  enddo
                  em = em / real(nnode*ntpump)
      
                  em2 = 0.
                  do i=1,nnode_pump*ntpump
                      em2 = em2 + Rppr_dia(i)
                  enddo
                  em2 = em2 / real(nnode_pump*ntpump)
              endif
              write(98,'(2e17.8)',advance='no') em,em2
              
              em=0
              em2=0
              if(aflag==1) call mean_zone_fft(em,3,nmat,Raar_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(nflag==1) call mean_zone_fft(em,4,nmat,Rnnr_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(tsflag==1) call mean_zone_fft(em,5,nmat,Rtstsr_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
              em=0
              em2=0
              if(trflag==1) call mean_zone_fft(em,6,nmat,Rtrtrr_dia,em2)
              write(98,'(2e17.8)',advance='no') em,em2
          endif ! End of if(Homoflag==1) then
          write(98,*)
          close(98)
      endif ! End of if(niter==0) then
      
      return
      endsubroutine printout_mean
!********************************************************************************!
!********************************************************************************! 
      ! Printout criteria at each iteration.
      subroutine printout_criteria(nobs,chisq,ohisq,niter,restart_niter,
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
      
      
      if(chisq(1) <= ohisq(1) .and. chisq(2) <= ohisq(2) .and.
     & chisq(4) <= ohisq(4) .and. chisq(3) <= ohisq(3) .and. 
     & chisq(5) <= ohisq(5)) then
          if(fflag==1) tol2=tol1
          if(sflag==1) tols2=tols1
          if(aflag==1) tola2=tola1
          if(nflag==1) toln2=toln1
          if(tsflag==1) tolts2=tolts1
          if(trflag==1) toltr2=toltr1
          if(pflag==1 .or. pflag2==1 .or. pflag3==1) tolp2=tolp1
          if(bchflag==1) tolBCH2=tolBCH1
      endif
      if(fflag==1) tol1=dabs(evar-pvar)/evar
      if(sflag==1) tols1=dabs(evars-pvars)/evars
      if(aflag==1) tola1=dabs(evara-pvara)/evara
      if(nflag==1) toln1=dabs(evarn-pvarn)/evarn
      if(tsflag==1) tolts1=dabs(evarts-pvarts)/evarts
      if(trflag==1) toltr1=dabs(evartr-pvartr)/evartr
      if(pflag==1 .or. pflag2==1 .or. pflag3==1)
     & tolp1=dabs(evarp-pvarp)/evarp
      if(bchflag==1) tolBCH1=dabs(evarBCH-pvarBCH)/evarBCH
          
      open(unit=98,file='O-criteria.dat',ACCESS='APPEND')
      ! If NAN or Infinite, change to 999
      call criteria2(fflag,tol1)
      call criteria2(sflag,tols1)
      call criteria2(aflag,tola1)
      call criteria2(nflag,toln1)
      call criteria2(tsflag,tolts1)
      call criteria2(trflag,toltr1)
      call criteria2(pflag,tolp1)
      call criteria2(bchflag,tolBCH1)
      
      !write(98,'(I4,I4,22e17.8)') (niter+restart_niter),nobs,
      write(98,'(I4,24e17.8)') (niter+restart_niter),
     & L2,L2_avg,L2_std,L2_cor,
     & L1,bigdif,werr,diflh,
     & tol1,evar,tols1,evars,tolp1,evarp,
     & tola1,evara,toln1,evarn,tolts1,evarts,toltr1,evartr,
     & tolBCH1,evarBCH
      
      close(98)
          
          
      return
      endsubroutine printout_criteria
!********************************************************************************!
!********************************************************************************! 
      !Print out Rfh, rhofh
      subroutine PrintoutCov(NODMAT,X,Y,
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
     & fflag,Rfh,Rffr_dia,
     & sflag,Rsh,Rssr_dia,
     & aflag,Rah,Raar_dia,
     & nflag,Rnh,Rnnr_dia,
     & tsflag,Rtsh,Rtstsr_dia,
     & trflag,Rtrh,Rtrtrr_dia)
     
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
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
     & Rnnr_dia(nmat),Rtstsr_dia(nmat),Rtrtrr_dia(nmat)
      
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
      endsubroutine PrintoutCov
!********************************************************************************!
!********************************************************************************! 
      ! Print out Jfh
      subroutine PrintoutSens(NODMAT,X,Y,
     * IDS,NELEM,NNODE,maxnhwdata,ndb,timeHdata,
     & nobwell,maxnhwdaet,noloc,notime,nob,printmessage,
     & Nsourc,Nelsrc,max_nsourc,max_nhead,nctimes,kct,
     & nmat,NNodeMat,NodMatMat,kode,
     & fflag,Jfh,sflag,Jsh,
     & aflag,Jah,nflag,Jnh,tsflag,Jtsh,trflag,Jtrh,
     * pflag,Jph_node,nnode_pump,ntpump,pumpt,node_to_be_est_pump,
     * bchflag,Joh_node,nnode_BCH,ntBCH,BCHt,node_to_be_est_BCH)
      
	use material
	IMPLICIT NONE
      EXTERNAL :: printmessage
      
	integer maxnd,maxnhwdata,nnode,nelem,
     & ndb,nodmat(nmat,5),ids,nmat
	real*8 x(NNODE),y(NNODE),tmax,timehdata(maxnhwdata)
      
      integer i,j,k,mm,n,nus
      
      parameter(maxnd=20000)
      
      integer nobwell,noloc(maxnhwdaet),notime(maxnhwdaet),
     & nob(maxnhwdaet,1499),maxnhwdaet   !yu-li changes from 100 to current number. Should be larger than "numtim". 
      
      integer fflag,sflag,aflag,nflag,tsflag,trflag
      
      real*8 Jfh(nmat,maxnhwdata),Jsh(nmat,maxnhwdata),
     & Jah(nmat,maxnhwdata),Jnh(nmat,maxnhwdata),
     & Jtsh(nmat,maxnhwdata),Jtrh(nmat,maxnhwdata)
      
      ! Estimate pumping yuli 2016.05.17 start
      integer pflag
      real*8 Jph_node(nnode_pump*ntpump,maxnhwdata)
      character*20 nstr
      integer ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 pumpt(maxnd)
      ! Estimate pumping yuli 2016.05.17 end
      
      ! Print out well into tecplot format
      Integer Nsourc(nctimes)
	Integer Nelsrc(nctimes,max_nsourc),tmp_Nelsrc(1,max_nsourc)
      Integer max_nsourc,max_nhead,nctimes,kct
      Integer NNodeMat,NodMatMat(nmat,9)
      character*20 VariableName
      
      ! Estimate boundary head yuli 2017.10.16
      integer bchflag
      real*8 Joh_node(nnode_BCH*ntBCH,maxnhwdata)
      integer ntBCH,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 BCHt(maxnd)
      
      real*8 tmp_Jph_node(nnode*ntpump,maxnhwdata)
      integer kode(nnode)
      real*8 tmp_Joh_node(nnode*ntBCH,maxnhwdata)
      
      
          ! nhwdata: timestep*obswellnum
          ! maxnhwdata: timestep*obswellnum*stress

          ! Printout Sensitivity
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
            if(pflag==1) then
              ! Place Jph into the full size matrix
              call bch_full_size_matrix(Jph_node,tmp_Jph_node,nnode,
     & nnode_pump,ntpump,maxnhwdata,node_to_be_est_pump)
              
              ! Printout
              VariableName='Jph'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Jph'//trim(adjustl(nstr))//'.dat')
                if(ntpump==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,Jph_node(:,ndb+mm),timehdata(ndb+mm),notime(i),
     &61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,Jph_node(:,ndb+mm),timehdata,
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
              ! Place Joh into the full size matrix
              call bch_full_size_matrix(Joh_node,tmp_Joh_node,nnode,
     & nnode_BCH,ntBCH,maxnhwdata,node_to_be_est_BCH)
              
              ! Insert value to the node next to the boundary node.
              call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,maxnhwdata,tmp_Joh_node)
              
              ! Printout
              VariableName='Joh'
              mm=0
              do i=1,nobwell
                write(nstr,*) noloc(i)
                open(unit=61,file='Joh'//trim(adjustl(nstr))//'.dat')
                if(ntBCH==1) then
                    call printout_node_contour(nnode,nelem,maxnhwdata,
     &NodMat,x,y,tmp_Joh_node(:,ndb+mm),timehdata(ndb+mm),notime(i),
     &61,VariableName)
                    tmp_Nelsrc(1,:)=0
                    tmp_Nelsrc(1,:)=Nelsrc(kct,:)
                    call well_tecplot_geometry(Nsourc(1),noloc(i),
     &              1,max_nsourc,x,y,Nnode,max_nhead,
     &              tmp_Nelsrc,1,ids,61)
                else
                    call printout_node_contour_3d(nnode,nelem,
     &maxnhwdata,NodMat,x,y,tmp_Joh_node(:,ndb+mm),timehdata,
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
      
      return
      endsubroutine PrintoutSens
!********************************************************************************!
!********************************************************************************! 
      subroutine bch_full_size_matrix(Joh_node,tmp_Joh_node,nnode,
     & nnode_BCH,ntBCH,maxnhwdata,node_to_be_est_BCH)
      implicit none
      
      integer nnode,nnode_BCH,ntBCH,maxnhwdata,
     & node_to_be_est_BCH(nnode_BCH)
      real*8 Joh_node(nnode_BCH*ntBCH,maxnhwdata),
     & tmp_Joh_node(nnode*ntBCH,maxnhwdata)
      
      integer i,j,k,m,n
      
      ! Place Joh into the full size matrix
      tmp_Joh_node(:,:)=-999 ! Set up the null value
      do k=1,maxnhwdata
          do m=1,ntBCH
              do j=1,nnode_BCH
                  i=(m-1)*nnode_BCH+j                  ! Order in Joh_node
                  n=(m-1)*nnode+node_to_be_est_BCH(j)  ! Order in tmp_Joh_node
                  tmp_Joh_node(n,k)=Joh_node(i,k)
              enddo
          enddo
      enddo
      
      return
      endsubroutine bch_full_size_matrix
!********************************************************************************!
!********************************************************************************! 
      subroutine bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,maxnhwdata,tmp_Joh_node)
      implicit none
      
      integer nnode,nmat,nodmat(nmat,5),kode(nnode),maxnhwdata,ntBCH,nus
      real*8 tmp_Joh_node(nnode*ntBCH,maxnhwdata)
      
      integer i,j,k,n(4),count
      real*8 tmp
      logical prescribed_head_element
      
      nus=4
      do j=1,nmat
          ! Node numbers belong to this element
          do i=1,nus
              n(i)=nodmat(j,i)
          enddo
          
          ! Check whether the element contains the prescribed head node.
          prescribed_head_element=.false.
          do i=1,nus
              if(kode(n(i))==1) prescribed_head_element=.true.
          enddo
          if(prescribed_head_element) then
              ! If the element contains the prescribed head node.
              do k=1,maxnhwdata
                  ! Calculate mean value
                  tmp=0
                  count=0
                  do i=1,nus
                      if(kode(n(i))==1) then
                          tmp=tmp+tmp_Joh_node(n(i),k)
                          count=count+1
                      endif
                  enddo
                  tmp=tmp/count
                  
                  ! Insert to the nearby node
                  do i=1,nus
                      if(kode(n(i))/=1) then
                          tmp_Joh_node(n(i),k)=tmp
                      endif
                  enddo
              enddo
          endif
      enddo
      
      return
      endsubroutine bch_nearby_node_adjust