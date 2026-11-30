program run
USE IFPORT
implicit none

 ! For GUI printout on screen
 interface
      subroutine printmessage(message)
        character*128 message
      end subroutine
 end interface
 
 integer cnt,len, status,i
 character c*80
 
 ! MPI
 include 'mpif.h'
 integer ierr,nprocs,myrank,NameLength
 character*64 Myname
      
!****************************************************************
 ! MPI
 call MPI_INIT(ierr)
 call MPI_COMM_SIZE(MPI_COMM_WORLD,nprocs,ierr)
 call MPI_COMM_RANK(MPI_COMM_WORLD,myrank,ierr)
 call MPI_Get_processor_name(Myname,NameLength,ierr)
 write(*,*) trim(myname), ' ranked ',myrank,' is alive'
 CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
!****************************************************************
    
 ! Close all files before executing the program.
 !do i=1,10000
 !    close(i)
 !enddo
 
 call slemain(printmessage,nprocs,myrank)
 
 if(myrank==0) then
   ! Delete hydrograph-temp
   OPEN (4,FILE = 'hydrograph-temp')
   close(4, status='delete')
   ! Close all files after executing the program.
   do i=1,10000
     close(i)
   enddo
 endif
 
 !pause
 !stop
!****************************************************************
 ! MPI
 CALL MPI_BARRIER(MPI_COMM_WORLD,ierr)
 CALL MPI_FINALIZE(ierr)
!****************************************************************
 stop   
 pause

end

! Print message
subroutine printmessage(message)
    implicit none
    character(*) message
    
    write(*,*) message
    !write(5,'(A)') message
    
    return 
end subroutine

! Print message
subroutine printmessage_5(message)
    implicit none
    character(*) message
    
    write(5,'(A)') message
    
    return 
end subroutine