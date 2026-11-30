******Fortran code for estimating storage through transient hydraulic tomography
******Written by Junfeng December 2003
******************************************************************
******************************************************************
      subroutine UpdateParameter(nelem,nmat,nodmat,kode,
     *hflag,Esth,inith,hdata,maxnhwdata,
     *fflag,Estf,initk,Rffr_dia,initRffr_dia,
     *sflag,ests,initss,Rssr_dia,initRssr_dia,
     *aflag,Esta,inita,Raar_dia,initRaar_dia,
     *nflag,estn,initn,Rnnr_dia,initRnnr_dia,
     *tsflag,Estts,initts,Rtstsr_dia,initRtstsr_dia,
     *trflag,esttr,inittr,Rtrtrr_dia,initRtrtrr_dia,
     *pflag,estp,initp,p_node,nnode,ntpump,nnode_pump,
     *node_to_be_est_pump,
     *bchflag,estBCH,initBCH,BCH_node,ntBCH,nnode_BCH,
     *node_to_be_est_BCH)
      use material
	implicit none
      
      integer nelem,MatGridNum,nmat,nodmat(nelem,5),kode(nnode)
      integer m,n,i,j
      
      integer fflag
	real*8 tmpfm,tmpf
	real*8 Estf(nmat),initk(nmat),Rffr_dia(nmat),initRffr_dia(nmat)
      
      integer sflag
	real*8 ests(nmat),initss(nmat),Rssr_dia(nmat),initRssr_dia(nmat)
      
      integer aflag
	real*8 Esta(nmat),inita(nmat),Raar_dia(nmat),initRaar_dia(nmat)
      
      integer nflag
	real*8 estn(nmat),initn(nmat),Rnnr_dia(nmat),initRnnr_dia(nmat)
      
      integer tsflag
	real*8 Estts(nmat),initts(nmat),Rtstsr_dia(nmat),initRtstsr_dia(nmat)
      
      integer trflag
	real*8 esttr(nmat),inittr(nmat),Rtrtrr_dia(nmat),initRtrtrr_dia(nmat)
      
      integer pflag
      integer nnode,ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 p_node(nnode*ntpump)
	real*8 estp(nnode_pump*ntpump),initp(nnode*ntpump)
      
      integer bchflag
      integer ntBCH,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 BCH_node(nnode*ntBCH)
	real*8 estBCH(nnode_BCH*ntBCH),initBCH(nnode*ntBCH)
      
      ! Printout pumping rate !@#
      real*8 tmp(nnode_pump,ntpump)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag,maxnhwdata
	real*8 esth(maxnhwdata),inith(maxnhwdata),hdata(maxnhwdata,2)
      
      
      ! Update h ! yu-li 2018.12.01
      !if(hflag==1) then
      !    do n=1,maxnhwdata
      !      hdata(n,2) = inith(n) + esth(n)
      !    enddo
      !endif
	
      if(fflag==1) then
          do n=1,nmat
            !tmpfm=log(initk(n))-0.5*initRffr_dia(n)
            !tmpf=exp(Estf(n)+tmpfm+0.5*Rffr_dia(n))
            tmpfm=log(initk(n))
            tmpf=exp(Estf(n)+tmpfm)
            satk_MatGrid(1,n) = tmpf
            satk_MatGrid(2,n) = tmpf
            
            !~
            !if(SATK_MatGrid(1,n)>100) then
            !  SATK_MatGrid(1:2,n)=100
            !endif
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            satk(1,n)=satk_MatGrid(1,MatGridNum)
            satk(2,n)=satk_MatGrid(2,MatGridNum)
          enddo
      endif

      !Update storages
      if (sflag==1) then
          do n=1,nmat
            !tmpfm=log(initss(n))-0.5*initRssr_dia(n)
            !tmpf=exp(ests(n)+tmpfm+0.5*Rssr_dia(n))
            tmpfm=log(initss(n))
            tmpf=exp(ests(n)+tmpfm)
            ss_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            ss(n)=ss_MatGrid(MatGridNum)
          enddo
      endif
      
      if(aflag==1)then
          do n=1,nmat
            !tmpfm=log(inita(n))-0.5*initRaar_dia(n)
            !tmpf=exp(Esta(n)+tmpfm+0.5*Raar_dia(n))
            tmpfm=log(inita(n))
            tmpf=exp(Esta(n)+tmpfm)
            alphak_MatGrid(1,n) = tmpf
            alphak_MatGrid(2,n) = tmpf
            if(idm_matgrid(n)/=1) alphat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            alphak(1,n)=alphak_MatGrid(1,MatGridNum)
            alphak(2,n)=alphak_MatGrid(2,MatGridNum)
            if(idm(n)/=1) alphat(n)=alphat_MatGrid(MatGridNum)
          enddo
      endif
      
      if(nflag==1)then
          do n=1,nmat
            !tmpfm=log(initn(n))-0.5*initRnnr_dia(n)
            !tmpf=exp(estn(n)+tmpfm+0.5*Rnnr_dia(n))
            tmpfm=log(initn(n))
            tmpf=exp(estn(n)+tmpfm)
            betak_MatGrid(1,n) = tmpf
            betak_MatGrid(2,n) = tmpf
            betat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            betak(1,n)=betak_MatGrid(1,MatGridNum)
            betak(2,n)=betak_MatGrid(2,MatGridNum)
            betat(n)=betat_MatGrid(MatGridNum)
          enddo
          
          ! If exp model
          do n=1,nmat
            !tmpfm=log(initn(n))-0.5*initRnnr_dia(n)
            !tmpf=exp(estn(n)+tmpfm+0.5*Rnnr_dia(n))
            tmpfm=log(initn(n))
            tmpf=exp(estn(n)+tmpfm)
            if(idm_matgrid(n)==1) alphat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            if(idm(n)==1) alphat(n)=alphat_MatGrid(MatGridNum)
          enddo
      endif
      
      if(tsflag==1)then
          do n=1,nmat
            !tmpfm=log(initts(n))-0.5*initRtstsr_dia(n)
            !tmpf=exp(Estts(n)+tmpfm+0.5*Rtstsr_dia(n))
            tmpfm=log(initts(n))
            tmpf=exp(Estts(n)+tmpfm)
            wcs_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            wcs(n)=wcs_MatGrid(MatGridNum)
          enddo
      endif

      if(trflag==1)then
          do n=1,nmat
            !tmpfm=log(inittr(n))-0.5*initRtrtrr_dia(n)
            !tmpf=exp(esttr(n)+tmpfm+0.5*Rtrtrr_dia(n))
            tmpfm=log(inittr(n))
            tmpf=exp(esttr(n)+tmpfm)
            wcr_MatGrid(n) = tmpf
            
            DLONG_MatGrid(n) = tmpf !!@
            DTR_MatGrid(n) = tmpf !!@
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,5)
            wcr(n)=wcr_MatGrid(MatGridNum)
            
            DLONG(n) = DLONG_MatGrid(MatGridNum) !!@
            DTR(n) = DTR_MatGrid(MatGridNum) !!@
          enddo
      endif
      
      if(pflag==1) then
          do n=1,nnode*ntpump
            !p_node(n) = initp(n)
            p_node(n) = 0 ! Set up the null value
          enddo
          do i=1,ntpump
            do n=1,nnode_pump
              m=(i-1)*nnode+node_to_be_est_pump(n)
              j=(i-1)*nnode_pump+n
              
              ! Avoid upward flux 
              if(estp(j)<-0.02) then
                  estp(j)=-0.02
              endif
                  
              p_node(m) = estp(j) + initp(m)
              !tmp(n,i) = p_node(m) !@#
            enddo
          enddo
          !do n=1,nnode_pump !@#
          !  write(7777,'(<ntpump>(4XF10.5))') (tmp(n,i),i=1,ntpump) !@#
          !enddo !@#
          
      !open(777,file='p_node.dat')
      !    do n=1,nnode*ntpump
      !      write(777,*) p_node(n)
      !    enddo
      !close(777)
          
          ! Insert value to the node next to the boundary node.
          call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntpump,1,p_node)
      endif
      
      if(bchflag==1) then
          do n=1,nnode*ntBCH
            !BCH_node(n) = initBCH(n)
            BCH_node(n) = -999 ! Set up the null value
          enddo
          do i=1,ntBCH
            do n=1,nnode_BCH
              m=(i-1)*nnode+node_to_be_est_BCH(n)
              j=(i-1)*nnode_BCH+n
              BCH_node(m) = estBCH(j) + initBCH(m)
              !tmp(n,i) = BCH_node(m) !@#
            enddo
          enddo
          !do n=1,nnode_BCH !@#
          !  write(7777,'(<ntBCH>(4XF10.5))') (tmp(n,i),i=1,ntBCH) !@#
          !enddo !@#
          
          ! Insert value to the node next to the boundary node.
          call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,1,BCH_node)
      endif
      
      
      return
      endsubroutine UpdateParameter
      subroutine UpdateParameter_3D(nelem,nmat,nodmat,kode,
     *hflag,Esth,inith,hdata,maxnhwdata,
     *fflag,Estf,initk,Rffr_dia,initRffr_dia,
     *sflag,ests,initss,Rssr_dia,initRssr_dia,
     *aflag,Esta,inita,Raar_dia,initRaar_dia,
     *nflag,estn,initn,Rnnr_dia,initRnnr_dia,
     *tsflag,Estts,initts,Rtstsr_dia,initRtstsr_dia,
     *trflag,esttr,inittr,Rtrtrr_dia,initRtrtrr_dia,
     *pflag,estp,initp,p_node,nnode,ntpump,nnode_pump,
     *node_to_be_est_pump,
     *bchflag,estBCH,initBCH,BCH_node,ntBCH,nnode_BCH,
     *node_to_be_est_BCH)
      use material
	implicit none
      
      integer nelem,MatGridNum,nmat,Nodmat(Nelem,9),kode(nnode)
      integer m,n,i,j
      
      integer fflag
	real*8 tmpfm,tmpf
	real*8 Estf(nmat),initk(nmat),Rffr_dia(nmat),initRffr_dia(nmat)
      
      integer sflag
	real*8 ests(nmat),initss(nmat),Rssr_dia(nmat),initRssr_dia(nmat)
      
      integer aflag
	real*8 Esta(nmat),inita(nmat),Raar_dia(nmat),initRaar_dia(nmat)
      
      integer nflag
	real*8 estn(nmat),initn(nmat),Rnnr_dia(nmat),initRnnr_dia(nmat)
      
      integer tsflag
	real*8 Estts(nmat),initts(nmat),Rtstsr_dia(nmat),initRtstsr_dia(nmat)
      
      integer trflag
	real*8 esttr(nmat),inittr(nmat),Rtrtrr_dia(nmat),initRtrtrr_dia(nmat)
      
      integer pflag
      integer nnode,ntpump,nnode_pump,node_to_be_est_pump(nnode_pump)
      real*8 p_node(nnode*ntpump)
	real*8 estp(nnode_pump*ntpump),initp(nnode*ntpump)
      
      integer bchflag
      integer ntBCH,nnode_BCH,node_to_be_est_BCH(nnode_BCH)
      real*8 BCH_node(nnode*ntBCH)
	real*8 estBCH(nnode_BCH*ntBCH),initBCH(nnode*ntBCH)
      
      ! Printout pumping rate !@#
      real*8 tmp(nnode_pump,ntpump)
      
      ! Update h ! yu-li 2018.12.01
      integer hflag,maxnhwdata
	real*8 esth(maxnhwdata),inith(maxnhwdata),hdata(maxnhwdata,2)
      
      
      ! Update h ! yu-li 2018.12.01
      !if(hflag==1) then
      !    do n=1,maxnhwdata
      !      hdata(n,2) = inith(n) + esth(n)
      !    enddo
      !endif
	
      if(fflag==1) then
          do n=1,nmat
            !tmpfm=log(initk(n))-0.5*initRffr_dia(n)
            !tmpf=exp(Estf(n)+tmpfm+0.5*Rffr_dia(n))
            tmpfm=log(initk(n))
            tmpf=exp(Estf(n)+tmpfm)
            satk_MatGrid(1,n) = tmpf
            satk_MatGrid(2,n) = tmpf
            satk_MatGrid(3,n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            satk(1,n)=satk_MatGrid(1,MatGridNum)
            satk(2,n)=satk_MatGrid(2,MatGridNum)
            satk(3,n)=satk_MatGrid(3,MatGridNum)
          enddo
      endif

      !Update storages
      if (sflag==1) then
          do n=1,nmat
            !tmpfm=log(initss(n))-0.5*initRssr_dia(n)
            !tmpf=exp(ests(n)+tmpfm+0.5*Rssr_dia(n))
            tmpfm=log(initss(n))
            tmpf=exp(ests(n)+tmpfm)
            ss_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            ss(n)=ss_MatGrid(MatGridNum)
          enddo
      endif
      
      if(aflag==1)then
          do n=1,nmat
            !tmpfm=log(inita(n))-0.5*initRaar_dia(n)
            !tmpf=exp(Esta(n)+tmpfm+0.5*Raar_dia(n))
            tmpfm=log(inita(n))
            tmpf=exp(Esta(n)+tmpfm)
            alphak_MatGrid(1,n) = tmpf
            alphak_MatGrid(2,n) = tmpf
            alphak_MatGrid(3,n) = tmpf
            if(idm_matgrid(n)/=1) alphat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            alphak(1,n)=alphak_MatGrid(1,MatGridNum)
            alphak(2,n)=alphak_MatGrid(2,MatGridNum)
            alphak(3,n)=alphak_MatGrid(3,MatGridNum)
            if(idm(n)/=1) alphat(n)=alphat_MatGrid(MatGridNum)
          enddo
      endif
      
      if(nflag==1)then
          do n=1,nmat
            !tmpfm=log(initn(n))-0.5*initRnnr_dia(n)
            !tmpf=exp(estn(n)+tmpfm+0.5*Rnnr_dia(n))
            tmpfm=log(initn(n))
            tmpf=exp(estn(n)+tmpfm)
            betak_MatGrid(1,n) = tmpf
            betak_MatGrid(2,n) = tmpf
            betak_MatGrid(3,n) = tmpf
            betat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            betak(1,n)=betak_MatGrid(1,MatGridNum)
            betak(2,n)=betak_MatGrid(2,MatGridNum)
            betak(3,n)=betak_MatGrid(3,MatGridNum)
            betat(n)=betat_MatGrid(MatGridNum)
          enddo
          
          ! If exp model
          do n=1,nmat
            !tmpfm=log(initn(n))-0.5*initRnnr_dia(n)
            !tmpf=exp(estn(n)+tmpfm+0.5*Rnnr_dia(n))
            tmpfm=log(initn(n))
            tmpf=exp(estn(n)+tmpfm)
            if(idm_matgrid(n)==1) alphat_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            if(idm(n)==1) alphat(n)=alphat_MatGrid(MatGridNum)
          enddo
      endif
      
      if(tsflag==1)then
          do n=1,nmat
            !tmpfm=log(initts(n))-0.5*initRtstsr_dia(n)
            !tmpf=exp(Estts(n)+tmpfm+0.5*Rtstsr_dia(n))
            tmpfm=log(initts(n))
            tmpf=exp(Estts(n)+tmpfm)
            wcs_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            wcs(n)=wcs_MatGrid(MatGridNum)
          enddo
      endif

      if(trflag==1)then
          do n=1,nmat
            !tmpfm=log(inittr(n))-0.5*initRtrtrr_dia(n)
            !tmpf=exp(esttr(n)+tmpfm+0.5*Rtrtrr_dia(n))
            tmpfm=log(inittr(n))
            tmpf=exp(esttr(n)+tmpfm)
            wcr_MatGrid(n) = tmpf
          enddo
          do n=1, nelem
            MatGridNum = nodmat(n,9)
            wcr(n)=wcr_MatGrid(MatGridNum)
          enddo
      endif
      
      if(pflag==1) then
          do n=1,nnode*ntpump
            !p_node(n) = initp(n)
            p_node(n) = -999 ! Set up the null value
          enddo
          do i=1,ntpump
            do n=1,nnode_pump
              m=(i-1)*nnode+node_to_be_est_pump(n)
              j=(i-1)*nnode_pump+n
              p_node(m) = estp(j) + initp(m)
              !tmp(n,i) = p_node(m) !@#
            enddo
          enddo
          !do n=1,nnode_pump !@#
          !  write(7777,'(<ntpump>(4XF10.5))') (tmp(n,i),i=1,ntpump) !@#
          !enddo !@#
          
      !open(777,file='p_node.dat')
      !    do n=1,nnode*ntpump
      !      write(777,*) p_node(n)
      !    enddo
      !close(777)
          
          ! Insert value to the node next to the boundary node.
          call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntpump,1,p_node)
      endif
      
      if(bchflag==1) then
          do n=1,nnode*ntBCH
            !BCH_node(n) = initBCH(n)
            BCH_node(n) = -999 ! Set up the null value
          enddo
          do i=1,ntBCH
            do n=1,nnode_BCH
              m=(i-1)*nnode+node_to_be_est_BCH(n)
              j=(i-1)*nnode_BCH+n
              BCH_node(m) = estBCH(j) + initBCH(m)
              !tmp(n,i) = BCH_node(m) !@#
            enddo
          enddo
          !do n=1,nnode_BCH !@#
          !  write(7777,'(<ntBCH>(4XF10.5))') (tmp(n,i),i=1,ntBCH) !@#
          !enddo !@#
          
          ! Insert value to the node next to the boundary node.
          call bch_nearby_node_adjust(nmat,nodmat,kode,nnode,
     & ntBCH,1,BCH_node)
      endif
      
      
      return
      endsubroutine
********************************************************************************
********************************************************************************
!***** calculate sensitivity array of Jdeltahs (deltah: Pressure head change
!****** between different timesteps; S: storage )
!*******samptime1 is the latter timestep and samptime2 is the early timestep
	Subroutine SensiJdeltahs(i,nelem,nnode,nhwdata,samptime1,nts,nus,
     *                	maxnhwdata,dt,nodmat,x,y,pms,
     *                    pmsic,adj_f,Jsh,samptime2)
	use material
	implicit none
	integer i,nelem,nnode,nhwdata,samptime1,nts,maxnhwdata,nus
	integer Nodmat(Nelem,9)
	real*8 pms(nnode,nts),pmsic(nnode),dt
	real*8 pg(8),adj(8),adj_f(nnode,0:nts)
	real*8 Jsh(nelem,maxnhwdata)
	real*8 x(nnode),y(nnode),pgtmp
	real*8 sun,w1,w2,term
	integer n,k,j,lnode,k2,ktmp
	integer samptime2

	k2=samptime1-samptime2
	ktmp=samptime2
	do n=1,nelem
		Jsh(n,i)=0.0
		term=ss(n)
		do k=samptime1,1,-1
			do j=1,nus
				lnode=nodmat(n,j)
				if (k==1) then
					pg(j)= (pms(lnode,k)-pmsic(lnode))/dt
				else
					pg(j)=(pms(Lnode,k)-pms(Lnode,k-1))/dt !pg(j) = dh/dt
					if (ktmp>=1) then
						if (k-1-k2 == 0) then
						pgtmp=(pms(lnode,k-k2)-pmsic(lnode))/dt
						else
						pgtmp=(pms(lnode,k-k2)-pms(lnode,k-1-k2))/dt
						endif
						pg(j)=pg(j)-pgtmp
					endif
				endif
				adj(j) = adj_f(Lnode,k)
			enddo !end of do loop j
			ktmp=ktmp-1
	        w1=x(nodmat(n,2))-x(nodmat(n,1))
	        w2=y(nodmat(n,4))-y(nodmat(n,1))
	       
		    Jsh(n,i)=Jsh(n,i)-term*sun(pg,adj,w1,w2)*dt
		enddo !end of do loop k
	enddo !end of do loop n
	return
	end
!****************************************************************************
!****************************************************************************
!*****Sample head differences between different time steps.
	subroutine SampleHeadChange(hdata,nnode,nelem,nodmat,pms,
     *           hdatait,nhwdata,nts,dt,latetime,earlytime,ndb,
     *           maxnhwdata)
      use sle_dims
      implicit none
	integer maxct
	parameter(maxct=100)
	integer nhwdata,nts,nnode,nelem,maxnhwdata
	real*8 latetime,earlytime,dt,avgplate,avgpearly
	real*8 hdata(maxnhwdata,2),hdatait(maxnhwdata)
	real*8 pms(nnode,nts)
	integer Nodmat(Nelem,9),nus
	integer i,j,n,ndb
	integer samptime1,samptime2
  
      open(unit=45, file='hdata_hchange.out')
      write(45,*) latetime,earlytime,nhwdata
	samptime1=int(latetime*1.01/dt)
	samptime2=int(earlytime*1.01/dt)
	nus = 4
      IF ( Nodmat(1,3)==Nodmat(1,4) .OR. Nodmat(1,4)==0 ) nus = 3
      do i=1,nhwdata
         n=int(hdata(i-1+ndb,1))
         !avgplate=0.
	   !avgpearly=0.
         do j=1,nus
           avgplate=avgplate+pms(n,samptime1)
		 avgpearly=avgpearly+pms(n,samptime2)
         enddo
         avgplate=avgplate!/nus
	   avgpearly=avgpearly!/nus
         write(45,*) hdata(i-1+ndb,1),avgplate,avgpearly,
     +		  avgplate-avgpearly
               hdatait(i-1+ndb)=avgplate-avgpearly
      enddo   
      close(45)
 
	return
      end

********************************************************************************
********************************************************************************
!-----A subroutine to update time information
      subroutine UpdateTimeDat(kct,nctimes,kprob,Mxprnt,
     & DT,DTMAX,DTMUL,TMAX,maxred,TIMKOD,
     & TomoDT,tomoDTmax,tomodtmul,TomoTMAX,tomomaxred,tomotimkod,
     & Outtim,Simtim,tomoOuttim,tomoSimtim,
     & numtim,tomonumtim)
	implicit none
      
	integer kct,nctimes,kprob,Mxprnt
      integer tomomaxred(nctimes),maxred
	real*8 TomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomotimkod(nctimes)
	real*8 DT,DTMAX,DTMUL,TMAX,TIMKOD
      
      real*8 tomoOuttim(Mxprnt,nctimes),tomoSimtim(Mxprnt,nctimes)
      real*8 Outtim(Mxprnt),Simtim(Mxprnt)
      
      integer tomonumtim(nctimes),numtim
      
!-----Update time information
	if (kprob.ne.1) then
	    DT=TomoDT(kct)
          DTMAX=tomoDTmax(kct)
          dtmul=tomodtmul(kct)
	    TMAX=TomoTMAX(kct)
          maxred=tomomaxred(kct)
          TIMKOD=tomotimkod(kct)
          Outtim(:)=tomoOuttim(:,kct)
          Simtim(:)=tomoSimtim(:,kct)
          numtim=tomonumtim(kct)
      else
          DT=TomoDT(kct)
          TMAX=TomoTMAX(kct)
		TIMKOD=tomotimkod(kct)
          numtim=tomonumtim(kct)
      endif
      
	return
	end
!-----A subroutine to update pumping information
	subroutine UpdateSrcDat(kct,nctimes,max_nsourc,
     & ncelsrc,qcsrc,ccsrc,stime,etime,tracstime,tracetime,
     & TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime)
	implicit none
      
	integer i
	
      ! Sources
	integer kct,nctimes,max_nsourc
	integer TomoNcelsrc(nctimes,max_nsourc)
	real*8 TomoQcsrc(nctimes,max_nsourc),
     & TomoCcsrc(nctimes,max_nsourc),
     & tomostarttime(nctimes,max_nsourc),
     & tomoendtime(nctimes,max_nsourc),
     & Tomotracstarttime(nctimes,max_nsourc),
     & tomotracendtime(nctimes,max_nsourc)
      
	integer ncelsrc(max_nsourc)
	real*8 qcsrc(max_nsourc),ccsrc(max_nsourc),
     & stime(max_nsourc),etime(max_nsourc),
     & tracstime(max_nsourc),tracetime(max_nsourc)
      
      
!-----Update pumping information
	do i=1,max_nsourc
          ncelsrc(i)=TomoNcelsrc(kct,i)
          qcsrc(i)=TomoQcsrc(kct,i)
          ccsrc(i)=TomoCcsrc(kct,i)
          stime(i)=tomostarttime(kct,i)
          etime(i)=tomoendtime(kct,i)
          tracstime(i)=tomotracstarttime(kct,i)
          tracetime(i)=tomotracendtime(kct,i)
      enddo
      
	return
	end

      subroutine UpdateTomography(kct,nctimes,max_nsourc,
     & ncelsrc,qcsrc,ccsrc,stime,etime,tracstime,tracetime,
     & TomoNcelsrc,TomoQcsrc,TomoCcsrc,tomostarttime,tomoendtime,
     & tomotracstarttime,tomotracendtime,
     & DT,DTMAX,DTMUL,TMAX,TIMKOD,
     & TomoDT,tomoTMAX)
	implicit none
      
	integer i
	integer kct
	
      ! Sources
	integer max_nsourc,nctimes
	integer TomoNcelsrc(nctimes,max_nsourc)
	real*8 TomoQcsrc(nctimes,max_nsourc),
     & TomoCcsrc(nctimes,max_nsourc),
     & tomostarttime(nctimes,max_nsourc),
     & tomoendtime(nctimes,max_nsourc),
     & Tomotracstarttime(nctimes,max_nsourc),
     & tomotracendtime(nctimes,max_nsourc)
      
	integer ncelsrc(max_nsourc)
	real*8 qcsrc(max_nsourc),ccsrc(max_nsourc),
     & stime(max_nsourc),etime(max_nsourc),
     & tracstime(max_nsourc),tracetime(max_nsourc)
      
      ! Time
      integer kprob,mponly
      integer maxred
	real*8 TomoDT(nctimes),tomoDTmax(nctimes),tomodtmul(nctimes),
     & TomoTMAX(nctimes),tomotimkod(nctimes)
	real*8 DT,DTMAX,DTMUL,TMAX,TIMKOD
      
      
!-----Update pumping information
	do i=1,max_nsourc
          ncelsrc(i)=TomoNcelsrc(kct,i)
          qcsrc(i)=TomoQcsrc(kct,i)
          ccsrc(i)=TomoCcsrc(kct,i)
          stime(i)=tomostarttime(kct,i)
          etime(i)=tomoendtime(kct,i)
          tracstime(i)=tomotracstarttime(kct,i)
          tracetime(i)=tomotracendtime(kct,i)
      enddo
      
!-----Update time information
	!if (kprob.ne.1) then
	!    DT=TomoDT(kct)
	!	 !DTMAX=tomoDTmax(kct)
      !    !dtmul=tomodtmul(kct)
	!    TMAX=TomoTMAX(kct)
      !    !maxred=tomomaxred(kct)
	!    if (mponly==1) then
      !        TIMKOD=tomotimkod(kct)
      !    else
      !        timkod=-1
      !    endif
      !endif
      
	return
	end