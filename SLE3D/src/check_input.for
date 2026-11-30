      !============================================================================!
      ! This file is used to check whether input parameters and variables 
      ! make sense or not.
      !
      ! Added by yu-li 2015.10.08
      !============================================================================!
      
      subroutine check_input(InputCheckFlag,printmessage,ModDims23)
      use sle_dims
      !implicit none
      EXTERNAL :: printmessage
      
      integer input_error,input_warning,stat,InputCheckFlag
      character*128 string
      character*20 filename
      
      character*64 filprob,filgrid,filsim,filsource,filtime
      character*64 filnmat,filobwell,filnxy,filncn,filnbndy,filnbc
      character*64 filsle,filprior,filefdata,filehdata
      character*40 wellname
      
      real*8 moisture
      
      integer ,allocatable :: kode(:),node(:)
	real*8 Hardxy(2),HardData(17)
	real*8 ,allocatable :: n(:),x(:),y(:),TimeHData(:),outtim2(:)
	real*8 ,allocatable :: tomodt(:),tomotmax(:),tomodtmax(:),
     & tomodtmul(:),tomotimkod(:)
      character*40 ,allocatable :: obvname(:)
      
      ! Estimate pumping rate
      real*8 pumpt(maxnd)
      
      ! Estimate boundary head
      real*8 BCHt(maxnd)
      
      ! Restart
      character*20 title(1),nstr
      real*8 Rffr,estf
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      WRITE (string,*) 'Start checking input files.' 
      CALL PRINTMESSAGE(trim(adjustl(string)))
        
      input_error = 0
      input_warning = 0
      open(92,file='O-error message.dat')
      !write(92,*)
      !rewind(92)
      open(93,file='O-warning message.dat')
      !write(93,*)
      !rewind(93)

      
      ! Open files
      ! Files for forward
      filprob = 'problem.dat'
      filgrid = 'grid.dat'
      filsim = 'simulation.dat'
      filsource = 'sources.dat'
      filtime = 'time.dat'
      filnmat = 'material.dat'
      filobwell = 'obwell.dat'
      filnxy = 'node.dat'
      filncn = 'element.dat'
      filnbndy = 'boundary.dat'
      filnbc = 'bc.dat'

      ! Files for inverse
	filsle    = 'sle.con'
	filprior  = 'prior.con'
	filefdata = 'hard.dat'
	filehdata = 'InvObs.dat'



      ! problem.dat
      filename=filprob
      OPEN (12,FILE = filprob,status='old',err=998,iostat=stat)
      rewind(12)
      read (12,*,iostat=stat,err=999,end=999) title
      READ (12,*,iostat=stat,err=999,end=999) mponly
      READ (12,*,iostat=stat,err=999,end=999) nout
      READ (12,*,iostat=stat,err=999,end=999) kprob     !code for problem type
      READ (12,*,iostat=stat,err=999,end=999) kfltyp    !kfltyp: flow field type
      READ (12,*,iostat=stat,err=999,end=999) ihead
      close(12)
      
      !IF ( mponly ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_error = 1
      !ENDIF
      !IF ( nout ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_error = 1
      !ENDIF
      IF ( kprob<1 .OR. kprob>4 ) THEN
        WRITE (string,*) 'CHECK KPROB in problem.dat.'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be 1, 2, 3, or 4.'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( kfltyp<0 .OR. kfltyp>2 ) THEN
        WRITE (string,*) 'CHECK KFLTYP in problem.dat.'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be 0, 1, or 2.'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( ihead<0 .OR. ihead>1 ) THEN
        WRITE (string,*) 'CHECK IHEAD in problem.dat.'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be 0 or 1.'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      
      ! grid.dat
      filename=filgrid
      OPEN (17,FILE = filgrid,status='old',err=998,iostat=stat)
      rewind(17)
      READ (17,*,iostat=stat,err=999,end=999) nelem
      READ (17,*,iostat=stat,err=999,end=999) nnode
      close(17)
      
      IF ( nelem<=0 ) THEN
        WRITE (string,*) 'Check nelem in grid.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should > 0.'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( nnode<3 ) THEN
        WRITE (string,*) 'Check nnode in grid.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should >= 3.'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      
      ! node.dat
      filename=filnxy
      OPEN (13,FILE = filnxy,status='old',err=998,iostat=stat)
      rewind(13)
      if(allocated(x)) deallocate (x)
      allocate (x(nnode))
      if(allocated(y)) deallocate (y)
      allocate (y(nnode))
      if(ModDims23==2) then
        do i=1,nnode
          read(13,*,iostat=stat,err=999,end=999) 
     &         nn,x(nn),y(nn),temp,temp,temp
        enddo
      else
        do i=1,nnode
          read(13,*,iostat=stat,err=999,end=999) 
     &         nn,x(nn),y(nn),z,temp,temp,temp
        enddo
      endif
      close(13)
      
      
      ! simulation.dat
      filename=filsim
      OPEN (18,FILE = filsim,status='old',err=998,iostat=stat)
      rewind(18)
      READ (18,*,iostat=stat,err=999,end=999) itschm   !ietration scheme:1 for Picard iteration scheme; 2 for Newton-Raphson iteration scheme
      READ (18,*,iostat=stat,err=999,end=999) lump !Indicates which scheme is used for storage terms
      !2  for Diagonal lumping, as in Finite Diff.
      !1  for Lumped Scheme
      !0  for Consistent Scheme

      READ (18,*,iostat=stat,err=999,end=999) nvar !Indicates the variation of conductivity and moisture capacity within an element for the 
      !integration of element matrices; 0  for constant (equal to average of nodes, 1  for linear variation.
      READ (18,*,iostat=stat,err=999,end=999) itermx !The maximum number of non-linear iterations.
      READ (18,*,iostat=stat,err=999,end=999) xif !Time weighting factor for the flow equation (implicit, explicit, or crack-nikson)
      READ (18,*,iostat=stat,err=999,end=999) xic !Time weighting factor for transport equation
      READ (18,*,iostat=stat,err=999,end=999) tol !Tolerance for pressure head Convergence (L)
      READ (18,*,iostat=stat,err=999,end=999) epsf !Convergence limit for Flow equation solver
      READ (18,*,iostat=stat,err=999,end=999) epsv !Convergence limit for velocity equation solver
      READ (18,*,iostat=stat,err=999,end=999) epsc !Convergence limit for transport equation solver
      close(18)
      
      IF ( itschm<1 .OR. itschm>2 ) THEN
        WRITE (string,*) 'CHECK ITSCHM in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF     
      IF ( lump<0 .OR. lump>2 ) THEN
        WRITE (string,*) 'CHECK LUMP in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF 
      IF ( nvar<0 .OR. nvar>1 ) THEN
        WRITE (string,*) 'CHECK NVAR in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( itermx<2 ) THEN
        WRITE (string,*) 'CHECK ITERMX in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( xif>1.0 ) THEN
        WRITE (string,*) 'CHECK XI FOR FLOW in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( xic<0 .OR. xic>1.0 ) THEN
        WRITE (string,*) 'CHECK XI FOR TRANSPORT in simulation.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      !IF ( tol ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_warning = 1
      !ENDIF
      !IF ( epsf ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_warning = 1
      !ENDIF
      !IF ( epsv ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_warning = 1
      !ENDIF
      !IF ( epsc ) THEN
      !  WRITE (string,*) ''
      !  write (92,*) trim(adjustl(string))
      !  input_warning = 1
      !ENDIF
      
      
      ! element.dat
      filename=filncn
      OPEN (14,FILE = filncn,status='old',err=998,iostat=stat)
      rewind(14)
      if(ModDims23==2) then
        do i=1,nelem
          read(14,*,iostat=stat,err=999,end=999) 
     &          temp,temp,temp,temp,temp,temp,temp
        enddo
      else
        do i=1,nelem
          read(14,*,iostat=stat,err=999,end=999) 
     &          temp,temp,temp,temp,temp,temp,temp,temp,temp,temp,temp
        enddo
      endif
      close(14)
      
      
      ! material.dat
      filename=filnmat
      OPEN (15,FILE = filnmat,status='old',err=998,iostat=stat)
      rewind(15)
      read(15,*,iostat=stat,err=999,end=999) nmat
      IF ( nmat<1 ) THEN
        WRITE (string,*) 'Check nmat in material.dat'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      if(allocated(n)) deallocate (n)
      allocate (n(nmat))
      if(ModDims23==2) then
        do i=1,nmat
          read(15,*,iostat=stat,err=999,end=999) Kx,Ky,n(i),Ss
          IF ( Kx<0 .OR. Ky<0 .or. n(i)<0 .or. n(i)>1.0 .or. Ss<0 ) THEN
            WRITE (string,*) 'Check ',i,'th Kx,Ky,n,Ss in material.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &Kx<0 .or. Ky<0 .or. n(i)<0 .or. n(i)>1.0 .or. Ss<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
   !       IF ( Ss>1.0 ) THEN
   !         WRITE (string,*) 'Check ',i,'th Kx,Ky,n,Ss in material.dat'
   !         write (93,*) trim(adjustl(string))
   !         WRITE (string,*) 'Should not 
   !  &Ss>1.0'
   !         write (92,*) trim(adjustl(string))
   !         input_warning = 1
   !       ENDIF
        enddo
      else
        do i=1,nmat
          read(15,*,iostat=stat,err=999,end=999) Kx,Ky,Kz,n(i),Ss
          IF ( Kx<0 .OR. Ky<0 .or. n(i)<0 .or. n(i)>1.0 .or. Ss<0 ) THEN
            WRITE (string,*) 'Check ',i,'th Kx,Ky,n,Ss in material.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &Kx<0 .or. Ky<0 .or. n(i)<0 .or. n(i)>1.0 .or. Ss<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
        enddo
      endif
      
      if(ModDims23==2) then
      ! Horizontal
      if (kfltyp==0) then
      
      ! Vertical, need to consider unsaturated parameters.
      else
        do i=1,nmat
            read(15,*,iostat=stat,err=999,end=999) ax,bx,ay,by,idm
            IF ( ax<0 .OR. bx<0 .or. ay<0 .or. by<0) THEN
              WRITE (string,*) 
     &          'Check ',i,'th ax,bx,ay,by in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &ax<0 .OR. bx<0 .or. ay<0 .or. by<0'
              write (92,*) trim(adjustl(string))
              input_error = 1
            ENDIF
            if(idm<0 .or. idm>3) then
              WRITE (string,*) 'Check ',i,'th idm in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &idm<0 .or. idm>3'
              write (92,*) trim(adjustl(string))
              input_error = 1
            endif
        enddo

        do i=1,nmat
            read(15,*,iostat=stat,err=999,end=999) at,bt,wcs,wcr
            IF ( at<0 .OR. bt<0 .or. wcs<0 .or. wcs>1.0 .or. 
     &           wcr<0 .or. wcs<=wcr .or. !wcr>0.1 .or. 
     &           wcs>n(i)+0.1) THEN
              WRITE (string,*) 
     &            'Check ',i,'th at,bt,wcs,wcr in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &at<0 .OR. bt<0 .or. wcs<0 .or. wcs>1.0 .or. 
     &wcr<0 .or. wcs<=wcr .or. 
     &wcs>n(i)+0.1'
              write (92,*) trim(adjustl(string))
              input_error = 1
            ENDIF
        enddo
      endif
      else
        do i=1,nmat
            read(15,*,iostat=stat,err=999,end=999) ax,bx,ay,by,az,bz,idm
            IF ( ax<0 .OR. bx<0 .or. ay<0 .or. by<0) THEN
              WRITE (string,*) 
     &          'Check ',i,'th ax,bx,ay,by in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &ax<0 .OR. bx<0 .or. ay<0 .or. by<0'
              write (92,*) trim(adjustl(string))
              input_error = 1
            ENDIF
            if(idm<0 .or. idm>3) then
              WRITE (string,*) 'Check ',i,'th idm in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &idm<0 .or. idm>3'
              write (92,*) trim(adjustl(string))
              input_error = 1
            endif
        enddo

        do i=1,nmat
            read(15,*,iostat=stat,err=999,end=999) at,bt,wcs,wcr
            IF ( at<0 .OR. bt<0 .or. wcs<0 .or. wcs>1.0 .or. 
     &           wcr<0 .or. wcs<=wcr .or. !wcr>0.1 .or. 
     &           wcs>n(i)+0.1) THEN
              WRITE (string,*) 
     &            'Check ',i,'th at,bt,wcs,wcr in material.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &at<0 .OR. bt<0 .or. wcs<0 .or. wcs>1.0 .or. 
     &wcr<0 .or. wcs<=wcr .or. 
     &wcs>n(i)+0.1'
              write (92,*) trim(adjustl(string))
              input_error = 1
            ENDIF
        enddo
        endif
      
      ! Tracer
      if(kprob>2) then
          do i=1,nmat
              read(15,*,iostat=stat,err=999,end=999) 
     &             dlong,dtr,dmol,bulkd
              IF ( dlong<0 .OR. dtr<0 .or. dmol<0 .or. bulkd<=0) THEN
                WRITE (string,*) 
     &              'Check ',i,'th dlong,dtr,dmol,bulkd in material.dat'
                write (92,*) trim(adjustl(string))
                WRITE (string,*) 'Should not 
     &dlong<0 .OR. dtr<0 .or. dmol<0 .or. bulkd<=0'
                write (92,*) trim(adjustl(string))
                input_error = 1
              ENDIF
          enddo
          
          read(15,*,iostat=stat,err=999,end=999) particoef
          read(15,*,iostat=stat,err=999,end=999) ak1
          read(15,*,iostat=stat,err=999,end=999) ak2
          read(15,*,iostat=stat,err=999,end=999) ak3
          read(15,*,iostat=stat,err=999,end=999) vlamda
          IF ( particoef<0 .OR. ak1<0 .or. ak2<0 .or. 
     &         ak3<0 .or. vlamda<0) THEN
            WRITE (string,*) 'Check xxx in material.dat'    !!!!!!
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &particoef<0 .OR. ak1<0 .or. ak2<0 .or. 
     &ak3<0 .or. vlamda<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
      endif
      close(15)

      
      ! boundary.dat
      filename=filnbndy
      OPEN (16,FILE = filnbndy,status='old',err=998,iostat=stat)
      rewind(16)
      read(16,*,iostat=stat,err=999,end=999) nbndry
      IF ( nbndry<3 ) THEN
        WRITE (string,*) 'Check nbndry in boundary.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not 
     &nbndry<3'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      if(allocated(kode)) deallocate (kode)
      allocate (kode(nnode))
      do i=1,nbndry
        read(16,*,iostat=stat,err=999,end=999) nn,kode(nn),kidec,inc,next,angnrm  !!! need to be check
        if(stat .ne. 0) goto 999
        IF ( kode(nn)<-2 .OR. kode(nn)>2 .or. kidec<0 .or. 
     &       kidec>1 ) THEN
            WRITE (string,*) 
     &          'Check ',i,'th boundary flags in boundary.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &kode(nn)<-2 .OR. kode(nn)>2 .or. kidec<0 .or. 
     &kidec>1'
            write (92,*) trim(adjustl(string))
            input_error = 1
        ENDIF
      enddo
      close(16)
      
      
      ! bc.dat
      filename=filnbc
      open(22,file=filnbc,status='old',err=998,iostat=stat)
      rewind(22)
      read(22,*,iostat=stat,err=999,end=999) nbcn
      IF ( nbcn<3 .or. nbcn/=nbndry ) THEN
        WRITE (string,*) 'Check nbcn in bc.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not 
     &nbcn<3 .or. nbcn/=nbndry'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      do i=1,nbcn
        read(22,*,iostat=stat,err=999,end=999) nn,x1,temp,temp,temp
        if(kode(nn)==2)  then	! Seepage face bc 2015.10.09
	      IF ( Kfltyp/=0 ) x1 = x1 - Ihead*Y(nn)! vertical flow, use pressure head
            IF ( x1<=-0.00001 .or. x1>=0.00001 ) THEN
                WRITE (string,*) 'Check seepage BC in bc.dat'
                write (92,*) trim(adjustl(string))
                WRITE (string,*) 'Should not 
     &x1<=-0.00001 .or. x1>=0.00001'
                write (92,*) trim(adjustl(string))
                input_error = 1
            ENDIF
	  endif
      enddo
      close(22)
      
      
      ! sources.dat
      filename=filsource
      OPEN (19,FILE = filsource,status='old',err=998,iostat=stat)
      rewind(19)
      read(19,*,iostat=stat,err=999,end=999) nctimes
      read(19,*,iostat=stat,err=999,end=999) pulse
      !IF ( nctimes<0 ) THEN
      !  WRITE (string,*) 'Check nctimes in sources.dat'
      !  write (92,*) trim(adjustl(string))
      !  input_error = 1
      !ENDIF
      !if(kprob>2) then
          !IF ( pulse ) THEN
          !  WRITE (string,*) ''
          !  write (92,*) trim(adjustl(string))
          !  input_error = 1
          !ENDIF
      !endif
      
      max_nsourc = 0
      do i=1,nctimes
          read(19,*,iostat=stat,err=999,end=999) nsourc
          if(nsourc > max_nsourc) max_nsourc = nsourc
          IF ( nsourc<0 ) THEN
            WRITE (string,*) 'Check nsourc in sources.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &nsourc<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          do j=1,nsourc
            read(19,*,iostat=stat,err=999,end=999) 
     &          Pnode,PRate,CRate,stime,etime,cstime,cetime,wellname
   !         IF ( (kprob==2 .or. kprobe==4) .and. stime>etime ) THEN
   !             WRITE (string,*) 'Check node number or pumping time 
   !  &in sources.dat'
   !             write (92,*) trim(adjustl(string))
   !             input_error = 1
   !         ENDIF
   !         IF ( kprob>=3 .and. cstime>cetime ) THEN
   !             WRITE (string,*) 'Check tracer time in sources.dat'
   !             write (92,*) trim(adjustl(string))
   !             input_error = 1
   !         ENDIF
             IF ( Pnode>nnode ) THEN
                WRITE (string,*) 
     &'Check pumping well node number in sources.dat'
                write (92,*) trim(adjustl(string))
                WRITE (string,*) 'Should not 
     &greater than maximum node number nnode'
                write (92,*) trim(adjustl(string))
                input_error = 1
              ENDIF
          enddo
      enddo
      close(19)
      
      
      ! time.dat
      if(kprob==1) then
          if(allocated(tomodt)) deallocate (tomodt)
          if(allocated(tomodtmax)) deallocate (tomodtmax)
          if(allocated(tomodtmul)) deallocate (tomodtmul)
          if(allocated(tomotmax)) deallocate (tomotmax)
          allocate(tomodt(nctimes),tomotmax(nctimes),
     & tomodtmax(nctimes),tomodtmul(nctimes))
          tomodt(:)=1
          tomodtmax(:)=1
          tomodtmul(:)=1
          tomotmax(:)=1
      else
          if(allocated(tomodt)) deallocate (tomodt)
          if(allocated(tomotmax)) deallocate (tomotmax)
          if(allocated(tomotimkod)) deallocate (tomotimkod)
          allocate(tomodt(nctimes),tomotmax(nctimes),
     & tomodtmax(nctimes),tomodtmul(nctimes),
     & tomotimkod(nctimes))
      tomotimkod=0
      filename=filtime
      
      ! Change format to multiple times
      OPEN (20,FILE = filtime,status='old',err=998,iostat=stat)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999) (tomotimkod(i),i=1,nctimes)
      if(allocated(outtim2)) deallocate(outtim2)
      allocate(outtim2(max(1,int(-minval(tomotimkod)))))
      outtim2=0
      do i=1,nctimes
          if(tomotimkod(i)<0) then
              read(20,*,iostat=stat,err=999) 
     & (outtim2(j),j=1,-tomotimkod(i))
          endif
      enddo
      rewind(20)
      if(stat<0) then
          ! Generate new time.dat
          ! Read
          read(20,*,iostat=stat,err=999,end=999) dt
          read(20,*,iostat=stat,err=999,end=999) dtmax
          read(20,*,iostat=stat,err=999,end=999) dtmul
          read(20,*,iostat=stat,err=999,end=999) tmax
          read(20,*,iostat=stat,err=999,end=999) maxred
          read(20,*,iostat=stat,err=999,end=999) timkod
          if(mponly==1 .and. timkod<0) then
              if(size(outtim2)<-timkod) then
                  deallocate(outtim2)
                  allocate(outtim2(int(-timkod)))
                  outtim2=0
              endif
              do i=1,-timkod
                  read(20,*,iostat=stat,err=999,end=999) outtim2(i)
              enddo
          endif
          
          ! Write
          rewind(20)
          write(20,'(<nctimes>(1XF15.8))') (dt,i=1,nctimes)
          write(20,'(<nctimes>(1XF15.8))') (dtmax,i=1,nctimes)
          write(20,'(<nctimes>(1XF15.8))') (dtmul,i=1,nctimes)
          write(20,'(<nctimes>(1XF15.8))') (tmax,i=1,nctimes)
          write(20,'(<nctimes>(1XI3))') (maxred,i=1,nctimes)
          write(20,'(<nctimes>(1XF15.8))') (timkod,i=1,nctimes)
          if(mponly==1) then 
              do i=1,nctimes
                  write(20,'(<-timkod>(1XF15.8))') 
     & (outtim2(j),j=1,-timkod)
              enddo
          endif
      endif
      close(20)
      
      
      OPEN (20,FILE = filtime,status='old',err=998,iostat=stat)
      rewind(20)
      read(20,*,iostat=stat,err=999,end=999) (tomodt(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999,end=999) (tomodtmax(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999,end=999) (tomodtmul(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999,end=999) (tomotmax(i),i=1,nctimes)
      read(20,*,iostat=stat,err=999,end=999) maxred
      read(20,*,iostat=stat,err=999,end=999) (tomotimkod(i),i=1,nctimes)
      if(size(outtim2)<-minval(tomotimkod)) then
          deallocate(outtim2)
          allocate(outtim2(int(-minval(tomotimkod))))
          outtim2=0
      endif
      
      do j=1,nctimes
          dt=tomodt(j)
          dtmax=tomodtmax(j)
          dtmul=tomodtmul(j)
          tmax=tomotmax(j)
          timkod=tomotimkod(j)
      IF ( dt<=0 .or. dtmax<=0 .or. dt>dtmax ) THEN
        WRITE (string,*) 'Check time.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be
     & dt>0 .or. dtmax>0 .or. dt<=dtmax'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( dtmul<1 .or. tmax<=0 ) THEN
        WRITE (string,*) 'Check time.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be
     & dtmul>=1 .or. tmax>0'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( maxred<=1 .or. dt>tmax ) THEN
        WRITE (string,*) 'Check time.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should be
     & maxred>1 .or. dt<=tmax'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      if(mponly==1 .and. timkod<0) then
        read(20,*,iostat=stat,err=999,end=999) (outtim2(i),i=1,-timkod)
        do i=1,-timkod
          outtim=outtim2(i)
          IF ( outtim<dt ) THEN
            WRITE (string,*) 'Check outtim in time.dat. Should >= dt.'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
        enddo
      endif
      enddo ! End of do i=1,nctimes
      close(20)
      
      !if(dt>stime .or. dt>etime .or. dt>cstime .or. dt>cetime) then
      !  WRITE (string,*) 'Should be dt < pumping/tracer start/end time.'
      !  write (92,*) trim(adjustl(string))
      !  input_error = 1
      !endif
      
      endif
      
      
      ! obwell.dat
      filename=filobwell
      OPEN (21,FILE = filobwell,status='old',err=998,iostat=stat)
      rewind(21)
      nhead_sum=0
      do i=1,nctimes
          read(21,*,iostat=stat,err=999,end=999) temp,nhead
          IF ( nhead<0 ) THEN
            WRITE (string,*) 'Check nhead in obwell.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &nhead<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          do j=1,nhead
              read(21,*,iostat=stat,err=999,end=999) nodhead,wellname
              nhead_sum = nhead_sum + 1
              IF ( nodhead>nnode ) THEN
                WRITE (string,*) 
     &'Check obwell node number in obwell.dat'
                write (92,*) trim(adjustl(string))
                WRITE (string,*) 'Should not 
     &greater than maximum node number nnode'
                write (92,*) trim(adjustl(string))
                input_error = 1
              ENDIF
          enddo
      enddo
      close(21)
      
      
!      ! Check the dimenssions of variable matrix
!      mband = 20 !!!! Used to define the dimensions of variable matrix.
!      mxprnt = 9999999
!      
!      nconc = 1   ! node amount for solute transport calculation.
!      IF ( kprob>2 .and. kprob<5 ) nconc = nnode ! If including solute transport.
!      do j=1,nctimes
!          dt=tomodt(j)
!          tmax=tomotmax(j)
!	if (KPROB.ne.1) then
!	  nts = tmax/dt+100000 
!	  ! nts: number of time step
!	  ! +10000 means we could have total amount of extra 10000 time steps. Yu-Li 2015.11.16
!		! dt may become smaller if there's reduction of dt; therefore, need extra nts.
!	else
!	  nts=1
!	endif
!	i = mband*nnode*2+nnode*17+nelem*3+nconc*6+mxprnt+max_nsourc*2+1
!	
!	if(i<0) then
!	    WRITE (string,*) 'nnode, nelem, max_nsourc is too large. Please 
!     &reduce one of them.'
!          write (92,*) trim(adjustl(string))
!          input_error = 1
!	elseif(i+nnode*nts<0) then
!	    WRITE (string,*) 'nts=tmax/dt is too large. Please increase dt 
!     &or reduce tmax in time.dat.'
!          write (92,*) trim(adjustl(string))
!          input_error = 1
!	endif
!      enddo ! End of do j=1,nctimes
      
      ! Check inversion input files
      if(mponly .ne. 1) then
      ! sle.con
      filename=filsle
      open (99,FILE = filsle,status='old',err=998,iostat=stat)
      rewind(99)
      read(99,*,iostat=stat,err=999,end=999) !linearpert  !1 = Calculate linearized perturbation; otherwise = not calculate.
      read(99,*,iostat=stat,err=999,end=999) !jonly  !If=1, stop after calculation of sensitivity, otherwise = continue
      read(99,*,iostat=stat,err=999,end=999) !mconly  !If=1, stop after covariance calculation, otherwise = continue
      read(99,*,iostat=stat,err=999,end=999) !nosample ! If=2, printout mat.out, rdata_f.out, rdata_a.out, and rdata_n.out; otherwise = no printout.
      read(99,*,iostat=stat,err=999,end=999) nsolver  !if=1, use LINPACK dgefs, if=2 use Numerical Recipes dsvdcmp
      read(99,*,iostat=stat,err=999,end=999) !iout     ! >=1: output x-cov between head(water content) and unsat par; 
                           ! >=2: output cov hh and ww; 
                           ! >=3: output adj-f Jfh Jsh Jnh Jfw Jaw Jnw
                           ! <1: no output
      read(99,*,iostat=stat,err=999,end=999) !iter     !If=1, iterate for parameters estimation; otherwise = stop after cokrig calculation.
      read(99,*,iostat=stat,err=999,end=999) lastiter  !Number of iterations with a loop
      read(99,*,iostat=stat,err=999,end=999) tolv      ! tol of var
      read(99,*,iostat=stat,err=999,end=999) tolh      ! tol of h
	read(99,*,iostat=stat,err=999,end=999) comloop   ! SSLE or SimSLE
	read(99,*,iostat=stat,err=999,end=999) MaxLoop   ! Stop at this number of loops. For Seq SLE.
	read(99,*,iostat=stat,err=999,end=999) ferr       !ferr:added directly to diagonal of primary variable
	read(99,*,iostat=stat,err=999,end=999) herr       !herr:weighting factor of stabilizer of first cut cokrig1
	read(99,*,iostat=stat,err=999,end=999) werr       !werr:weighting factor for dynamic stabilizer cokrig2
      close(99)
      
      IF ( nsolver<=0 .or. nsolver>2 ) THEN
        WRITE (string,*) 'Check nsolver in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not nsolver<=0 .or. nsolver>2'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( lastiter<=0 ) THEN
        WRITE (string,*) 'Check lastiter in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not lastiter<=0'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( tolv<=0 .or. tolh<=0 ) THEN
        WRITE (string,*) 'Check tolv and tolh in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not tolv<=0 .or. tolh<=0'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( comloop<1 .or. comloop>2 ) THEN
        WRITE (string,*) 'Check comloop in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not comloop<1 .or. comloop>2'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( comloop==2 .and. maxloop<1 ) THEN
        WRITE (string,*) 'Check maxloop in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not comloop==2 .and. maxloop<1'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      IF ( ferr<0 .or. herr<0 .or. werr<0 ) THEN
        WRITE (string,*) 'Check stabilizer in sle.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not ferr<0 .or. herr<0 .or. werr<0'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      
      ! prior.con
      filename=filprior
      open (44,FILE = filprior,status='old',err=998,iostat=stat)
      rewind(44)
      read(44,*,iostat=stat,err=999,end=999) nzone
      IF ( nzone<1 ) THEN
        WRITE (string,*) 'Check nzone in prior.con'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not nzone<1'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      do i=1,nzone
          read(44,*,iostat=stat,err=999,end=999) HomoFlag        !=1 homogeneous =2 heterogeneous
	    read(44,*,iostat=stat,err=999,end=999) Kxflag,Kyflag,Nflag,Ssflag !=1 to be estimated;  otherwise = not to be estimated  saturated parameters
	    read(44,*,iostat=stat,err=999,end=999) Alpha, beta, xn, xm !=1 to be estimated;  otherwise = not to be estimated  unsaturated hydraulic conductivity
	    read(44,*,iostat=stat,err=999,end=999) Alphaw,betaw, xnw,xmw ! moisture retention
    	
	    if(ModDims23==2) 
     & read(44,*,iostat=stat,err=999,end=999) cx,cy,var,model
	    if(ModDims23==3) 
     & read(44,*,iostat=stat,err=999,end=999) cx,cy,cz,var,model
    !cx :correlation scale of "f" at x coordinate
    !cy :correlation scale of "f" at y coordinate
    !var:variance of "f"
    !model:model code for f
          IF (Kxflag==1) THEN
          !IF ( cx<=0 .or. cy<=0 .or. model/=6 ) THEN    !!!!!!
          IF ( cx<=0 .or. cy<=0) THEN    !!!!!!
            WRITE (string,*) 'Check cx,cy,model in prior.con'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'cx,cy should > 0 or model should = 5,6.'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          endif
          IF ( Kxflag==1 .and. var==0) THEN
            WRITE (string,*) 'Check var of Kx in prior.con'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not Kxflag==1 .and. var==0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          if(ModDims23==2) 
     & read(44,*,iostat=stat,err=999,end=999) cxky,cyky,varky,modelky
          if(ModDims23==3) 
     & read(44,*,iostat=stat,err=999,end=999) 
     & cxky,cyky,czky,varky,modelky
          read(44,*,iostat=stat,err=999,end=999) cxn,cyn,varn,modeln
          
          if(ModDims23==2) 
     & read(44,*,iostat=stat,err=999,end=999) cxs,cys,vars,models
          if(ModDims23==3) 
     & read(44,*,iostat=stat,err=999,end=999) cxs,cys,czs,vars,models
          IF (Ssflag==1) THEN
          !IF ( cxs<=0 .or. cys<=0 .or. models/=6 ) THEN    !!!!!!
          IF ( cxs<=0 .or. cys<=0) THEN    !!!!!!
            WRITE (string,*) 'Check cxs,cys,models in prior.con'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &cxs<=0 .or. cys<=0 .or. models/=5,6'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          endif
          IF ( Ssflag==1 .and. vars==0) THEN
            WRITE (string,*) 'Check var of Ss in prior.con'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not Ssflag==1 .and. vars==0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          read(44,*,iostat=stat,err=999,end=999) cxax,cyax,varax,modelax
          read(44,*,iostat=stat,err=999,end=999) cxbx,cybx,varbx,modelbx
          read(44,*,iostat=stat,err=999,end=999) cxay,cyay,varay,modelay
          read(44,*,iostat=stat,err=999,end=999) cxby,cyby,varby,modelby
          read(44,*,iostat=stat,err=999,end=999) cxat,cyat,varat,modelat
          read(44,*,iostat=stat,err=999,end=999) cxbt,cybt,varbt,modelbt
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxwcs,cywcs,varwcs,modelwcs
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxwcr,cywcr,varwcr,modelwcr
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxdlong,cydlong,vardlong,modeldlong
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxdtr,cydtr,vardtr,modeldtr
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxdmol,cydmol,vardmol,modeldmol
          read(44,*,iostat=stat,err=999,end=999) 
     &          cxbulkd,cybulkd,varbulkd,modelbulkd
      enddo
      close(44)
      
      
      ! hard.dat
      filename=filefdata
      open (46,FILE = filefdata,status='old',err=998,iostat=stat)
      rewind(46)
      read(46,*,iostat=stat,err=999,end=999) nHardData  !number of f data
	IF ( nHardData<0 ) THEN
        WRITE (string,*) 'Check nHardData in hard.dat'
        write (92,*) trim(adjustl(string))
        WRITE (string,*) 'Should not nHardData<0'
        write (92,*) trim(adjustl(string))
        input_error = 1
      ENDIF
      
      do i=1,nHardData
         read(46,*,iostat=stat,err=999,end=999) Hardxy(1),Hardxy(2),
     &   HardData(2),HardData(3),HardData(4),HardData(5),
     &   HardData(6),HardData(7),HardData(8),HardData(9),
     &   HardData(10),HardData(11),HardData(12),HardData(13),
     &   HardData(14),HardData(15),HardData(16),HardData(17)
         
         IF ( Hardxy(1)<minval(x(:)) .or. Hardxy(1)>maxval(x(:)) .or. 
     & Hardxy(2)<minval(y(:)) .or. Hardxy(2)>maxval(y(:)) ) THEN
             WRITE (string,*) 'Check HardData x an y in hard.dat'
             write (92,*) trim(adjustl(string))
             WRITE (string,*) 'Should not 
     & Hardxy(1)<minval(x(:)) .or. Hardxy(1)>maxval(x(:)) .or. 
     & Hardxy(2)<minval(y(:)) .or. Hardxy(2)>maxval(y(:))'
             write (92,*) trim(adjustl(string))
             input_error = 1
         ENDIF
      enddo
      close(46)
      
      
      ! InvObs.dat
      filename=filehdata
      open (55,FILE = filehdata,status='old',err=998,iostat=stat)
      rewind(55)
      sum_nhwdaet=0
      do k=1,nctimes 
          dt=tomodt(k)
          tmax=tomotmax(k)
		read(55,*,iostat=stat,err=999,end=999) temp,nhwdaet
		sum_nhwdaet = sum_nhwdaet+ nhwdaet
		IF ( nhwdaet<0 ) THEN
            WRITE (string,*) 'Check nhwdaet in InvObs.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not nhwdaet<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
        ENDIF
        
        if(allocated(node)) deallocate (node)
        if(allocated(TimeHData)) deallocate (TimeHData)
        if(allocated(obvname)) deallocate (obvname)
        allocate (node(nhwdaet),TimeHData(nhwdaet),obvname(nhwdaet))
		do i=1,nhwdaet
		    if(kprob==1 .or. kprob==2) then
			    read(55,*,iostat=stat,err=999,end=999) 
     & node(i),obvname(i),TimeHData(i),hdata,fluxx,fluxy,moisture
			    IF ( moisture<0 .or. moisture>1.0 ) THEN
                    WRITE (string,*) 'Check xxx in InvObs.dat'   !!!!!!
                    write (92,*) trim(adjustl(string))
                    WRITE (string,*) 'Should not 
     &moisture<0 .or. moisture>1.0'
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                ENDIF
                IF ( kprob==2 .and. TimeHData(i)<dt*0.99 ) THEN
                    WRITE (string,*) 'Check xxx in InvObs.dat'   !!!!!!
                    write (92,*) trim(adjustl(string))
                    WRITE (string,*) 'Should not 
     &kprob==2 .and. TimeHData(i)<dt'
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                ENDIF
            elseif(kprob==3 .or. kprob==4) then
                read(55,*,iostat=stat,err=999,end=999) 
     & node(i),obvname(i),TimeHData(i),hdata,fluxx,fluxy,moisture,
     & conc !,con. flux
			    IF ( moisture<0 .or. moisture>1.0 .or.
     &           conc<0 ) THEN
                    WRITE (string,*) 'Check xxx in InvObs.dat'   !!!!!!
                    write (92,*) trim(adjustl(string))
                    WRITE (string,*) 'Should not 
     &moisture<0 .or. moisture>1.0 .or. conc<0'
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                ENDIF
                IF ( kprob==2 .and. TimeHData(i)<dt ) THEN
                    WRITE (string,*) 'Check xxx in InvObs.dat'   !!!!!!
                    write (92,*) trim(adjustl(string))
                    WRITE (string,*) 'Should not 
     &kprob==2 .and. TimeHData(i)<dt'
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                ENDIF
            endif
            ! Check node number and node name.
            do j=1,(i-1)
                if ( node(i)==node(j) .and. 
     &               obvname(i)==obvname(j) ) then
                elseif ( node(i)/=node(j) .and. 
     &               obvname(i)/=obvname(j) ) then
                else
                    write (string,*) 'Conflict node number and name 
     &at ',j,'th and',i,'th row in InvObs.dat in pumping event',k
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                endif
            enddo
            ! Check node number and observation time.
            do j=1,(i-1)
                IF ( node(i)==node(j) .and. 
     &               TimeHData(i)==TimeHData(j) ) THEN
                    WRITE (string,*) 'Repeated node number and time 
     &at ',j,'th and',i,'th row in InvObs.dat in pumping event',k
                    write (92,*) trim(adjustl(string))
                    input_error = 1
                ENDIF
            enddo
            ! Check observation time.
            if(kprob>1) then
              if(TimeHData(i)>tmax) then
                WRITE (string,*) 'Time at ',i,
     &'th row in InvObs.dat in pumping event',k,'> tmax.'
                write (93,*) trim(adjustl(string))
                input_warning = 1
              endif
            endif
		enddo
      enddo
      
      ! Number of observation should > 0.
      if(sum_nhwdaet<=0) then
          WRITE (string,*) 
     &           'Check InvObs.dat. Sum of nhwdaet should > 0.'
          write (92,*) trim(adjustl(string))
          input_error = 1
      ENDIF
      
      close(55)
      
      endif ! End of if(mponly .ne. 1) then
      
      
      ! Unnecessary input files
      ! time_vary_h_bc.dat
      filename='time_vary_h_bc.dat'
      open(90,file='time_vary_h_bc.dat')
      rewind(90)
      do kk=1,nctimes
        read(90,*,iostat=stat,err=999,end=99) total_node
99      if(stat<0) then
          do k=1,nctimes
            write(90,*) '0'
          enddo
          stat=0
          exit
        elseif(total_node==0) then
      
        else
          read(90,*,iostat=stat,err=999,end=999) total_time
          IF ( total_time<=0 ) THEN
            WRITE (string,*) 'Check total_time in time_vary_h_bc.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &total_time<=0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          read(90,*,iostat=stat,err=999,end=999) (time,i=1,total_time)
          i=1
1         read(90,*,iostat=stat,err=999,end=999) 
     & (nodehead,j=1,total_time+1)
          i=i+1
          if(i<=total_node) goto 1
        endif
      enddo
      close(90)     
      
      
      ! time_vary_f_bc.dat
      filename='time_vary_f_bc.dat'
      open(90,file='time_vary_f_bc.dat')
      rewind(90)
      do kk=1,nctimes
        read(90,*,iostat=stat,end=98) total_node
98      if(stat<0) then
          do k=1,nctimes
            write(90,*) '0'
          enddo
          stat=0
          exit
        elseif(total_node==0) then
      
        else
          read(90,*,iostat=stat,err=999,end=999) total_time
          IF ( total_time<=0 ) THEN
            WRITE (string,*) 'Check total_time in time_vary_f_bc.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &total_time<=0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          read(90,*,iostat=stat,err=999,end=999) (time,i=1,total_time)
          i=1
2         read(90,*,iostat=stat,err=999,end=999) 
     & (nodehead,j=1,total_time+1)
          i=i+1
          if(i<=total_node) goto 2
        endif
      enddo
      close(90)
      
      
      ! time_vary_seepage_f_bc.dat
      filename='time_vary_seepage_f_bc.dat'
      open(90,file='time_vary_seepage_f_bc.dat')
      rewind(90)
      do kk=1,nctimes
        read(90,*,iostat=stat,end=97) total_node
97      if(stat<0) then
          do k=1,nctimes
            write(90,*) '0'
          enddo
          stat=0
          exit
        elseif(total_node==0) then
      
        else
          read(90,*,iostat=stat,err=999,end=999) total_time
          IF ( total_time<=0 ) THEN
            WRITE (string,*) 
     &            'Check total_time in time_vary_seepage_f_bc.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &total_time<=0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          read(90,*,iostat=stat,err=999,end=999) (time,i=1,total_time)
          i=1
3         read(90,*,iostat=stat,err=999,end=999) 
     & (nodehead,j=1,total_time+1)
          i=i+1
          if(i<=total_node) goto 3
        endif
      enddo
      close(90)
      
      
      ! time_vary_h_ic.dat
      filename='time_vary_h_ic.dat'
      open(90,file='time_vary_h_ic.dat')
      rewind(90)
      read(90,*,iostat=stat,end=92) k
92    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(k==0) then
      
      else
        do kk=1,nctimes
          read(90,*,iostat=stat,err=999,end=999) 
     & (nodehead,j=1,nnode)
        enddo
      endif
      close(90)
      
      
      ! time_vary_c_bc.dat
      filename='time_vary_c_bc.dat'
      open(90,file='time_vary_c_bc.dat')
      rewind(90)
      do kk=1,nctimes
        read(90,*,iostat=stat,end=87) total_node
87      if(stat<0) then
          do k=1,nctimes
            write(90,*) '0'
          enddo
          stat=0
          exit
        elseif(total_node==0) then
      
        else
          read(90,*,iostat=stat,err=999,end=999) total_time
          IF ( total_time<=0 ) THEN
            WRITE (string,*) 
     &            'Check total_time in time_vary_c_bc.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &total_time<=0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          read(90,*,iostat=stat,err=999,end=999) (time,i=1,total_time)
          i=1
4         read(90,*,iostat=stat,err=999,end=999) 
     & (nodehead,j=1,total_time+1)
          i=i+1
          if(i<=total_node) goto 4
        endif
      enddo
      close(90)
      
      
      ! river.dat
      filename='river.dat'
      open(90,file='river.dat')
      rewind(90)
      read(90,*,iostat=stat,end=90) k
90    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(k==0) then
      
      else
        do kk=1,k
          read(90,*,iostat=stat,err=999,end=999) kkk
          do kkkk=1,kkk
              read(90,*,iostat=stat,err=999,end=999) 
          enddo
        enddo
      endif
      close(90)
      
      
      ! ERTDipole.dat
      filename='ERTDipole.dat'
      open(21,file='ERTDipole.dat')
      read(21,*,iostat=stat,err=999,end=83) temp,ERTflag
83    if(stat<0) then
          write(21,*) '0 0'
          stat=0
      elseif(ERTflag==0) then
      
      else
      rewind(21)
      nhead_sum=0
      do i=1,nctimes
          read(21,*,iostat=stat,err=999,end=999) temp,nhead
          IF ( nhead<0 ) THEN
            WRITE (string,*) 'Check nhead in ERTDipole.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not 
     &nhead<0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          do j=1,nhead
              read(21,*,iostat=stat,err=999,end=999) nodhead,wellname
              nhead_sum = nhead_sum + 1
              IF ( nodhead>nnode ) THEN
                WRITE (string,*) 
     &'Check obwell node number in ERTDipole.dat'
                write (92,*) trim(adjustl(string))
                WRITE (string,*) 'Should not 
     &greater than maximum node number nnode'
                write (92,*) trim(adjustl(string))
                input_error = 1
              ENDIF
          enddo
      enddo
      endif
      close(21)
      
      
      ! validation_control.dat
      filename='validation_control.dat'
      open(91,file='validation_control.dat')
      rewind(91)
      read(91,*,iostat=stat,err=999,end=96) validationFlag
96    if(stat<0) then
          write(91,*) '0'
          stat=0
          validationFlag=0
      elseif(validationFlag == 0) then
      
      else
          read(91,*,iostat=stat,err=999,end=999) Ks_validation
          read(91,*,iostat=stat,err=999,end=999) Ss_validation
          read(91,*,iostat=stat,err=999,end=999) iter_max_vali
          if(Ks_validation .ne. 1 .and. Ss_validation .ne. 1) then
              WRITE (string,*) 'Check xxx in validation_control.dat'    !!!!!!
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &Ks_validation .ne. 1 .and. Ss_validation .ne. 1'
              write (92,*) trim(adjustl(string))
              input_error = 1
          endif
          if(iter_max_vali<1) then
              WRITE (string,*) 'Check xxx in validation_control.dat'    !!!!!!
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &iter_max_vali<1'
              write (92,*) trim(adjustl(string))
              input_error = 1
          endif
      endif
      close(91)
      
      
      ! validation_h.dat
      if(validationFlag == 0) then
      
      else
        filename='validation_h.dat'
        open(91,file='validation_h.dat',status='old',
     &       err=998,iostat=stat)
        rewind(91)
        if(kprob==1) then
            timkod=-1
        else
          if(timkod>=0 .or. nhead_sum==0) then
            WRITE (string,*) 'timkod in time.dat should <0 and 
     &should have obv wells'
            write (92,*) trim(adjustl(string))
            input_error = 1
          endif
        endif
        do i=1,-timkod*nhead_sum
          read(91,*,iostat=stat,err=999,end=999) 
        enddo
        close(91)
      endif
      
      
      if(mponly .ne. 1) then
      ! truematerial.dat
      !if(fflag==1 .or. sflag==1) then
      filename='truematerial.dat'
      open(90,file='truematerial.dat')
      rewind(90)
      read(90,*,iostat=stat,end=95) truef
95    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(truef==0) then
      
      else
          do i=1,nmat
            read(90,*,iostat=stat,err=999,end=999) truef,tmp,tmp,trues
            IF ( truef<=0 .or. trues<=0) THEN
              WRITE (string,*) 
     &              'Check truef in truematerial.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not 
     &truef<=0 .or. trues<=0'
              write (92,*) trim(adjustl(string))
              input_error = 1
            ENDIF
          enddo
      endif
      close(90)
      !endif
      
      ! pumpinginput.dat
      filename='pumpinput.dat'
      open(90,file='pumpinput.dat')
      rewind(90)
      read(90,*,iostat=stat,end=94) pflag
94    if(stat<0) then
          write(90,*) '0'
          stat=0
          ntpump=1
      elseif(pflag==0) then
          ntpump=1
      else
          read(90,*,iostat=stat,err=999,end=999) cxp,cyp,ctp,varp,modelp
          IF ( cxp<=0 .or. cyp<=0 .or. ctp<=0 .or. modelp/=6 ) THEN    !!!!!!
            WRITE (string,*) 'Check cxp,cyp,ctp,modelp in pumpinput.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 
     &'cxp,cyp,ctp should > 0 or modelp should = 6.'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          IF (varp==0) THEN
            WRITE (string,*) 'Check varp of p in pumpinput.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not pflag==1 .and. varp==0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          read(90,*,iostat=stat,err=999,end=999) npdata
          do i=1,npdata
              read(90,*,iostat=stat,err=999,end=999)
          enddo
          
          read(90,*,iostat=stat,err=999,end=999) ntpump
          pumpt(1)=0
          do i=1,ntpump
              read(90,*,iostat=stat,err=999,end=999) pumpt(i+1)
          enddo
      endif
      close(90)
      
      ! truematerial.dat
      if(pflag==1) then
        filename='truepumping.dat'
        open(90,file='truepumping.dat')
        rewind(90)
        read(90,*,iostat=stat,end=93) nctimes_1
93      if(stat<0) then
          write(90,*) '0'
          stat=0
        elseif(nctimes_1<=0) then
          
        elseif(nctimes_1>1) then
          WRITE (string,*) 'Check nctimes in truepumping.dat'
          write (92,*) trim(adjustl(string))
          WRITE (string,*) 'Should not nctimes>1'
          write (92,*) trim(adjustl(string))
          input_error = 1
        else
          read(90,*,iostat=stat,err=999,end=999) nsourc_1
          do i=1,nsourc_1
            k=0
      	  read (90,*,iostat=stat,err=999,end=999) TomoNcelsrc,
     *TomoQcsrc,tmp,tomostarttime,tomoendtime!,tmp,tmp,tmp
            do j=1,ntpump
              if(tomostarttime==pumpt(j)) k=k+1 
              if(tomoendtime==pumpt(j)) k=k+1
            enddo
            if(k/=2) then
              WRITE (string,*) 'Check start/end time of the ',
     &i,' source in truepumping.dat'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'Should not start/end time /= pumpt'
              write (92,*) trim(adjustl(string))
              WRITE (string,*) 'pumpt are in pumpinput.dat'
              write (92,*) trim(adjustl(string))
              input_error = 1
            endif
          enddo
        endif
        close(90)
      endif
      
      ! BCHinput.dat
      filename='BCHinput.dat'
      open(90,file='BCHinput.dat')
      rewind(90)
      read(90,*,iostat=stat,end=91) bchflag
91    if(stat<0) then
          write(90,*) '0'
          stat=0
          ntBCH=1
      elseif(bchflag==0) then
          ntBCH=1
      else
          read(90,*,iostat=stat,err=999,end=999) cxp,cyp,ctp,varp,modelp
          IF ( cxp<=0 .or. cyp<=0 .or. ctp<=0 .or. modelp/=6 ) THEN    !!!!!!
            WRITE (string,*) 
     & 'Check cxBCH,cyBCH,ctBCH,modelBCH in BCHinput.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 
     &'cxBCH,cyBCH,ctBCH should > 0 or modelBCH should = 6.'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          IF (varp==0) THEN
            WRITE (string,*) 'Check varBCH of BCH in BCHinput.dat'
            write (92,*) trim(adjustl(string))
            WRITE (string,*) 'Should not bchflag==1 .and. varBCH==0'
            write (92,*) trim(adjustl(string))
            input_error = 1
          ENDIF
          
          read(90,*,iostat=stat,err=999,end=999) nBCHdata
          do i=1,nBCHdata
              read(90,*,iostat=stat,err=999,end=999)
          enddo
          
          read(90,*,iostat=stat,err=999,end=999) ntBCH
          BCHt(1)=0
          do i=1,ntBCH
              read(90,*,iostat=stat,err=999,end=999) BCHt(i+1)
          enddo
      endif
      close(90)
      
      ! Restart inversion with old estimated field estf and residual covariance Rffr.
      filename=trim(adjustl(Title(1)))//'.dat'
      write(nstr,'(A7)') trim(adjustl(Title(1)))
      if(trim(adjustl(nstr))=='RESTART') then
        OPEN(21,FILE=trim(adjustl(Title(1)))//'.dat',form='binary',
     &       status='old',err=998,iostat=stat)
        rewind(21)
        close(21)
      endif
      
      ! hflag.dat
      filename='hflag.dat'
      open(90,file='hflag.dat')
      rewind(90)
      read(90,*,iostat=stat,end=89) k
89    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(k==0) then
      
      else
          read(90,*,iostat=stat,err=999,end=999) 
      endif
      close(90)
      
      ! nkl.dat
      filename='nkl.dat'
      open(90,file='nkl.dat')
      rewind(90)
      read(90,*,iostat=stat,end=88) k
88    if(stat<0) then
          if(nmat<1500) then
            write(90,'(I7,A)') nmat,' ! Number of stored leading eigens'
          else
           write(90,'(A,A)') '1500',' ! Number of stored leading eigens'
          endif
          write(90,*) '0.0001 0.000001 0.0001','  ! delta' 
          stat=0
      elseif(k==0) then
      
      else
          read(90,*,iostat=stat,err=999,end=999) 
      endif
      close(90)
      
      ! grid_irr.dat
      filename='grid_irr.dat'
      open(90,file='grid_irr.dat')
      rewind(90)
      read(90,*,iostat=stat,end=86) k
86    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(k==0) then
      
      else
          read(90,*,iostat=stat,err=999,end=999)
      endif
      close(90)
      
      ! flux123input.dat
      filename='flux123input.dat'
      open(90,file='flux123input.dat')
      rewind(90)
      read(90,*,iostat=stat,end=85) k
85    if(stat<0) then
          write(90,*) '0 0 0'
          stat=0
      elseif(k==0) then
      
      else
          !read(90,*,iostat=stat,err=999,end=999)
      endif
      close(90)
      
      ! flux123hard.dat
      filename='flux123hard.dat'
      open(90,file='flux123hard.dat')
      rewind(90)
      read(90,*,iostat=stat,end=84) k
84    if(stat<0) then
          write(90,*) '0'
          stat=0
      elseif(k==0) then
      
      else
          do i=1,k
              read(90,*,iostat=stat,err=999,end=999)
          enddo
      endif
      close(90)
      
      endif ! End of if(mponly .ne. 1) then
      
      
      ! Open and read error
998   if(stat>0) then
        WRITE (string,*) 'Input file ',filename,' does not exist.'
        write (92,*) trim(adjustl(string))
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        input_error = 1
      endif      
999   if(stat>0) then
        WRITE (string,*) 'Input file ',filename,' variables type error.'
        write (92,*) trim(adjustl(string))
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        input_error = 1
      elseif(stat<0) then
        WRITE (string,*) 'Input file ',filename,
     &                   ' does not contain enough data.'
        write (92,*) trim(adjustl(string))
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        input_error = 1
      endif
      
      
      ! Summary
      if(input_error == 1) then
        InputCheckFlag=1
        WRITE (string,*) 'Error in input files. Please check 
     &"error message.dat" for more information.'
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        close(92)
        return
      else
        WRITE (string,*) 'No unreasonable values in input files. 
     &Start running VSAFT2.'
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        call PrintMessage('')
        call PrintMessage_5('')
        close(92, status='delete')
      endif
      
      if(input_warning == 1) then
        WRITE (string,*) 'Warning in input files. Please check 
     &"warning message.dat" for more information.'
        CALL PRINTMESSAGE(trim(adjustl(string)))
        call PrintMessage_5(trim(adjustl(string)))
        close(93)
      else
    !    WRITE (string,*) 'No unreasonable values in input files. 
    ! &Start running VSAFT2.'
    !    call PRINTMESSAGE(trim(adjustl(string)))
        close(93, status='delete')
      endif
      
      
      return
      end subroutine check_input
      
      subroutine check_input2(ModDims23)
      !implicit none
      
      integer stat
      character*20 filename
      
      ! 2-D and 3-D. Model Dimension.
      integer ModDims23
      
      
      ! function.dat
      filename='function.dat'
      open(90,file='function.dat')
      rewind(90)
      read(90,*,iostat=stat,end=87) i
      read(90,*,iostat=stat,end=87) i
      read(90,*,iostat=stat,end=87) i
      read(90,*,iostat=stat,end=87) i,j
      read(90,*,iostat=stat,end=87) rp,rq1,rq2,rq3,rq,rw,rc,rcq
87    if(stat<0) then
          write(90,*) '3','   ! 2: 2-D. 3: 3-D.'
          write(90,*) '0','   ! 1: unconfined. 0: confined.'
          write(90,*) '0','  ! 0: nctimes parallel. 1: solver parallel.'
          write(90,*) '1 2',' ! 0: Pert. 1: Adj.'!,
    ! & ' ! 1: FullySatAdjoint1. 
    ! & ! 2: FullySatAdjoint2. 
    ! & ! 3: VariableSatAdjoint'
          write(90,*) '1 0 0 0 0 0 0 0',' ! rp,rq1,rq2,rq3,rq,rw,rc,rcq'
          write(90,*) '2',
     & ' ! 1: Reduced order by SVD. 2: Full matrix. 3: No update.'
          stat=0
      endif
      close(90)
      
      return
      end subroutine