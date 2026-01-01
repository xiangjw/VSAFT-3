!restart.f is a subprogram to make program can restart from the previous pumping tests.

***********************************************************************************
***********************************************************************************
!	WriteRestart is used for storing information for latter usage by junfeng 2004
!	The information stored here includes:
!     1) residual variance of hydraulic conductivity (rcov(1~k1-1)).
!     2) previously estimated hydraulic conductivity (rcov(k3~k4-1)).
!     3) residual variance of specific storage (Rssr(nelem))
!     4) previously estimated specific storage( ests(nelem))
	subroutine WriteRestart(rcov,K1,k3,K4,k6,ndb,nde,kwell,
     +	nhwdata,psad,pvar,Rssr,ests,nelem,WriteOption)
	dimension rcov(k6)
	integer nelem,WriteOption
	real*8 Rssr((nelem*nelem+nelem)/2),ests(nelem)
	character*64 FileName

	if (WriteOption==0) then !write out the last pumping test
		open(21,file='Restart.dat',form='binary')
	else !writ out based on the writeoption. For instance, writeoption=3
	     !means writing our for every 3 pumping tests
		write(FileName,'(I4.4)') kwell
		OPEN(21,FILE='Restart'//trim(FileName)//'.dat',form='binary')
	endif

!	write parameters
	write(21) ndb,nde,kwell,nhwdata,psad,pvar

!	write hydraulic conductivity 
	write(21) (rcov(i),i=1,K1-1)
	write(21) (rcov(i),i=k3,k4-1)

!	write storage 
	write(21) (Rssr(i),i=1,(nelem*nelem+nelem)/2)
	write(21) (ests(i), i=1,nelem) 
	close(21)
	return
	end
!--------------------------------------------------------------------------------
	subroutine ReadRestart(rcov,K1,k3,K4,k6,ndb,nde,kwell,
     +	nhwdata,psad,pvar,Rssr,ests,nelem)
	dimension rcov(k6)
	integer nelem
	real*8 Rssr((nelem*nelem+nelem)/2),ests(nelem)

	OPEN(21,FILE='Restart.dat',form='binary')
!	read parameters
	read(21) ndb,nde,kwell,nhwdata,psad,pvar,time_All
	READ(21) (rcov(i),i=1,K1-1)
	READ(21) (rcov(i),i=k3,k4-1)
	read(21) (Rssr(i),i=1,(nelem*nelem+nelem)/2)
	read(21) (ests(i), i=1,nelem) 

	close(21)
	RETURN
	END
***********************************************************************************
***********************************************************************************
!	WriteRestart is used for storing information for latter usage by junfeng 2004
!	The information stored here includes:
!     1) residual covariance (Rffr(nelem*nelem+nelem)/2)).
!     2) previously estimated (estf(nelem)).
	subroutine WriteRestart_zone(Rffr,isize,estf,nelem,FileID)
      
	integer nelem,WriteOption
      integer*8 isize
	real*8 Rffr(isize),estf(nelem)
      integer FileID
      
      
	write(FileID) (Rffr(i),i=1,isize)
	write(FileID) (estf(i),i=1,nelem) 

	
	return
	endsubroutine WriteRestart_zone
!--------------------------------------------------------------------------------
	subroutine ReadRestart_zone(Rffr,isize,estf,nelem,FileID)
	
	integer nelem
      integer*8 isize
	real*8 Rffr(isize),estf(nelem)
      integer FileID

	
	read(FileID) (Rffr(i),i=1,isize)
	read(FileID) (estf(i),i=1,nelem) 

	
	RETURN
      ENDsubroutine ReadRestart_zone
!--------------------------------------------------------------------------------
	subroutine InitRestart_zone(Rffr,isize,nmat,var,Rffr_dia,initRffr_dia)
	
      integer*8 isize
      integer nmat
	real*8 Rffr(isize),var,initRffr_dia(nmat),Rffr_dia(nmat)
      
      integer i
      
      ! Initialization for restart
      do i=1,nmat
          Rffr_dia(i)=Rffr(i*(i+1)/2)
          initRffr_dia(i)=var
      enddo
      
	
	RETURN
      ENDsubroutine InitRestart_zone
!--------------------------------------------------------------------------------
	subroutine InitRestart_zone_fft(Rffr_fft,ncompfft,nmat,var,
     & Rffr_dia,initRffr_dia)
	
      integer ncompfft,nmat
	real*8 Rffr_fft(ncompfft,3,nmat),var,initRffr_dia(nmat),Rffr_dia(nmat)
      
      integer i
      
      ! Initialization for restart
      !do i=1,nmat
      !    Rffr_dia(i)=Rffr(i*(i+1)/2)
      !    initRffr_dia(i)=var
      !enddo
      
	
	RETURN
      ENDsubroutine InitRestart_zone_fft
***********************************************************************************
***********************************************************************************
!	WriteRestart is used for storing information for latter usage by junfeng 2004
!	The information stored here includes:
!     1) residual covariance (Rffr(nelem*nelem+nelem)/2)).
!     2) previously estimated (estf(nelem)).
	subroutine WriteRestart_zone_fft(Rffr,ncomp,estf,nelem,FileID)
      
	integer nelem,ncomp
      !integer*8 isize
	real*8 Rffr(ncomp,3,nelem),estf(nelem)
      integer FileID
      
      
      do i=1,nelem
          do k=1,3
              do j=1,ncomp
	            write(FileID) Rffr(j,k,i)
              enddo
          enddo
      enddo
	write(FileID) (estf(i),i=1,nelem) 

	
	return
	endsubroutine WriteRestart_zone_fft
!--------------------------------------------------------------------------------
	subroutine ReadRestart_zone_fft(Rffr,ncomp,estf,nelem,FileID)
	
	integer nelem,ncomp
      !integer*8 isize
	real*8 Rffr(ncomp,3,nelem),estf(nelem)
      integer FileID

	
      do i=1,nelem
          do k=1,3
              do j=1,ncomp
	            read(FileID) Rffr(j,k,i)
              enddo
          enddo
      enddo
	read(FileID) (estf(i),i=1,nelem) 

	
	RETURN
      ENDsubroutine ReadRestart_zone_fft
      
      
      subroutine restartbackup(filgrid,filprob,filnxy,filncn,
     &             filnbndy,filnbc,filnmat,filsource,
     &             filsim,filtime,filobwell,filsle,
     &             filprior,filehdata,
     &			 filefdata,filMatElement,path_restart)
      USE IFPORT
      IMPLICIT NONE
	EXTERNAL :: printmessage
      integer(4) istat
      CHARACTER*264 filgrid,filout,filprob,filnxy,filncn,
     &filnbndy,filnbc,filnmat,filsource,filsim,filtime,
     &filobwell,filobv,filsle,filebc,filprior,filehdata,
     &filefdata,filesdata,filfout,filsout,filhout,filMatElement
      LOGICAL(4) result
      integer restart_niter
      logical dirExists
      integer str_length_current,str_length_parent
      CHARACTER*400 path_current,path_parent,path_restart
      CHARACTER*400 folder_name_restart,folder_name_current,tmp_nstr
      
      CHARACTER*20 nstr
      integer i
      integer(4) istatus
      ! Get current directory path
      istat=getcwd(path_current) ! Get current directory path
      str_length_current=len(trim(adjustl(path_current)))
      
      ! Get parent directory path
      do i=str_length_current,1,-1
        write(nstr,*) path_current(i:i)
        if(trim(adjustl(nstr))=='\') then
            exit
        endif
      enddo
      path_parent=path_current(1:i-1)
      
      ! Get folder name
      folder_name_current=
     & path_current(i+1:str_length_current)
      folder_name_restart=
     & 'Restart-'//path_current(i+1:str_length_current)
      
      ! Change directory
      istatus=chdir(path_parent)
      
      ! Check whether new folder exits or not 
      inquire(directory=folder_name_restart,exist=dirExists)
      if (dirExists) then
        write(*,*) 
     &  "Directory already exists: '"//trim(folder_name_restart)//"'"
        write(*,*) 'Please delete it.'
        !return
      else
        write(*,*) 
     &  "Creating new directory: '"//trim(folder_name_restart)//"'"
        result=MAKEDIRQQ(trim(adjustl(folder_name_restart)))
      endif
      path_restart=trim(adjustl(path_parent))//
     &'\'//trim(adjustl(folder_name_restart))
      
      ! Copy files
      tmp_nstr='copy "'//trim(adjustl(folder_name_current))//
     &         '.vsaft2" "'//trim(adjustl(path_parent))//
     & '\Restart-'//trim(adjustl(folder_name_current))//'.vsaft2"'
      result=system(trim(adjustl(tmp_nstr)))
      
      istatus=chdir(path_current)
      tmp_nstr='copy '//trim(adjustl(filprob))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filgrid))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filMatElement))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filsim))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filsource))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filtime))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filnmat))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filobwell))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filnxy))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filncn))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filnbndy))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filnbc))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filsle))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filprior))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filehdata))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//trim(adjustl(filefdata))//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'time_vary_f_bc.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'time_vary_h_bc.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'time_vary_seepage_f_bc.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'truematerial.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'pumpinput.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'truepumping.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      tmp_nstr='copy '//'validation_control.dat'//
     &         ' "'//trim(adjustl(path_restart))//'"'
      result= system(trim(adjustl(tmp_nstr)))
      
      
      return
      endsubroutine restartbackup
      
      