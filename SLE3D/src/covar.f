
********************************************************************************
********************************************************************************
      subroutine stats_zone(evar,i,nmat)
      USE material
	IMPLICIT NONE
	
      integer nmat
      real*8 evar,em,est(nmat)
      integer n,i
      
      if(i==1) then
          est(:)=satk_MatGrid(1,:)
      elseif(i==2) then
          est(:)=ss_MatGrid(:)
      elseif(i==3) then
          est(:)=alphak_MatGrid(1,:)
      elseif(i==4) then
          do n=1,nmat
            if(idm_matgrid(n)==1) then
                est(n)=alphat_MatGrid(n)
            else
                est(n)=betak_MatGrid(1,n)
            endif
          enddo
      elseif(i==5) then
          est(:)=wcs_MatGrid(:)
      elseif(i==6) then
          est(:)=wcr_MatGrid(:)
      endif
      
      em = 0.
      do n=1,nmat
          em = em + log(est(n))
      enddo
      em = em / real(nmat)
      
      evar = 0.      
      do n=1,nmat
          evar = evar + (log(est(n)) - em)**2
      enddo 
      evar = evar / real(nmat)
      
      return
      endsubroutine stats_zone
********************************************************************************
********************************************************************************
      subroutine stats(evar,est,nmat)
      USE material
	IMPLICIT NONE
	
      integer nmat
      real*8 evar,em,est(nmat)
      integer i
      
      em = 0.
      do i=1,nmat
          em = em + est(i)
      enddo
      em = em / real(nmat)
      
      evar = 0.      
      do i=1,nmat
          evar = evar + (est(i) - em)**2
      enddo 
      evar = evar / real(nmat)
      
      return
      endsubroutine stats
********************************************************************************
********************************************************************************
      subroutine mean_zone(em,i,nmat,Rffr_dia,em2)
      USE material
	IMPLICIT NONE
	
      integer nmat
      real*8 em,est(nmat),Rffr_dia(nmat),em2
      integer n,i
      
      ! Mean f
      if(i==1) then
          est(:)=satk_MatGrid(1,:)
      elseif(i==2) then
          est(:)=ss_MatGrid(:)
      elseif(i==3) then
          est(:)=alphak_MatGrid(1,:)
      elseif(i==4) then
          do n=1,nmat
            if(idm_matgrid(n)==1) then
                est(n)=alphat_MatGrid(n)
            else
                est(n)=betak_MatGrid(1,n)
            endif
          enddo
      elseif(i==5) then
          est(:)=wcs_MatGrid(:)
      elseif(i==6) then
          est(:)=wcr_MatGrid(:)
      endif
      
      em = 0.
      do n=1,nmat
          em = em + est(n)
      enddo
      em = em / real(nmat)
      
      ! Mean Rffr
      do n=1,nmat
          est(n)=Rffr_dia(n)
      enddo
      
      em2 = 0.
      do n=1,nmat
          em2 = em2 + est(n)
      enddo
      em2 = em2 / real(nmat)
      
      return
      endsubroutine mean_zone
********************************************************************************
********************************************************************************
      subroutine mean_zone_fft(em,i,nmat,Rffr_dia,em2)
      USE material
	IMPLICIT NONE
	
      integer nmat
      !integer*8 isize
      real*8 em,est(nmat),Rffr_dia(nmat),em2
      integer n,i
      
      ! Mean f
      if(i==1) then
          est(:)=satk_MatGrid(1,:)
      elseif(i==2) then
          est(:)=ss_MatGrid(:)
      elseif(i==3) then
          est(:)=alphak_MatGrid(1,:)
      elseif(i==4) then
          do n=1,nmat
            if(idm_matgrid(n)==1) then
                est(n)=alphat_MatGrid(n)
            else
                est(n)=betak_MatGrid(1,n)
            endif
          enddo
      elseif(i==5) then
          est(:)=wcs_MatGrid(:)
      elseif(i==6) then
          est(:)=wcr_MatGrid(:)
      endif
      
      em = 0.
      do n=1,nmat
          em = em + est(n)
      enddo
      em = em / real(nmat)
      
      ! Mean Rffr
      do n=1,nmat
          est(n)=Rffr_dia(n)
      enddo
      
      em2 = 0.
      do n=1,nmat
          em2 = em2 + est(n)
      enddo
      em2 = em2 / real(nmat)
      
      return
      endsubroutine mean_zone_fft
********************************************************************************
********************************************************************************
      