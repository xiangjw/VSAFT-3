     
c	this function calculate the coefficient of the elements..
	real*8 function Rc(x1,x2)
	real*8 x1,x2
		if(abs(x1-x2)>1e-6) Rc=1.
		if(abs(x1-x2)<1e-6) Rc=36.
	return
	end	
