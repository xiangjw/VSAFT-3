program run
USE IFPORT
implicit none

integer cnt,len, status,i
character c*80

 cnt = command_argument_count ()
 if(cnt<1) then
     write(*,*) "Please put your data directroy as commend argument. For example: slerun c:\test"
 else
     call get_command_argument (1, c, len, status)
     if (status == 0) then
        if( CHANGEDIRQQ(c)) then
            call slemain(1,0)
        else
          write (*,*) 'Set data directory failed!'
        endif
     else
          write (*,*) 'Get command argument failed!'
     endif
 endif
end

