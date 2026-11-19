import ifj26.*

def f(a: Int): Int | String =
  if a < 0 then
    return "neg"
  else
    return a

@main
def main(): Unit =
  val ok = 0
