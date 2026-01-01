	MODULE MATERIAL
	IMPLICIT NONE
	real*8,allocatable :: SATK(:,:),SS(:),POR(:),ALPHAK(:,:),
     &  BETAK(:,:),ALPHAT(:),BETAT(:),WCS(:),WCR(:),DLONG(:),
     & DTR(:),DMOL(:),BULKD(:)
	integer,allocatable:: IDM(:)
      
      ! Solute
	real*8 AK1,AK2,AK3,VLAMDA
      
      ! DNAPL
      real*8,allocatable:: SatDnapl(:)
	!real*8,allocatable ::  htem(:,:)
	
	! Yu-Li 2016.01.11 Separate material and computational grid start.
      real*8,allocatable:: SATK_MatGrid(:,:),SS_MatGrid(:),
     & POR_MatGrid(:),ALPHAK_MatGrid(:,:),BETAK_MatGrid(:,:),
     & ALPHAT_MatGrid(:),BETAT_MatGrid(:),WCS_MatGrid(:),WCR_MatGrid(:),
     & DLONG_MatGrid(:),DTR_MatGrid(:),DMOL_MatGrid(:),BULKD_MatGrid(:)
	integer,allocatable:: IDM_MatGrid(:)
      ! Yu-Li 2016.01.11 Separate material and computational grid end.
      
      ! ERT
      integer ERTflag
      integer,allocatable:: dipole(:,:)
      
      END MODULE MATERIAL
      
      module message
      implicit none
      private
      public ::  message_function
      abstract interface
          subroutine message_function(x) 
              character(*) , intent(in) :: x
          end subroutine
      end interface
      end module message
      