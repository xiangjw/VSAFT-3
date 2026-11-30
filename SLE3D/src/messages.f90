! Host progress messages. The host registers a C callback with
! sle_set_message_callback; printmessage forwards (null-terminated) text to it,
! or writes to stdout when none is registered.
module sle_messages
  use, intrinsic :: iso_c_binding
  implicit none
  abstract interface
    subroutine msg_cb(text) bind(C)
      import :: c_char
      character(kind=c_char), intent(in) :: text(*)
    end subroutine msg_cb
  end interface
  procedure(msg_cb), pointer :: callback => null()
end module sle_messages

subroutine sle_set_message_callback(cb) bind(C, name='sle_set_message_callback')
  use sle_messages
  type(c_funptr), value :: cb
  if (c_associated(cb)) then
    call c_f_procpointer(cb, callback)
  else
    callback => null()
  end if
end subroutine sle_set_message_callback

subroutine printmessage(message)
  use sle_messages
  character(len=*), intent(in) :: message
  if (associated(callback)) then
    call callback(trim(message)//c_null_char)
  else
    write(*,*) trim(message)
  end if
end subroutine printmessage

subroutine printmessage_5(message)
  character(len=*), intent(in) :: message
  write(5,'(A)') message
end subroutine printmessage_5
