import ifj26.*

type Num = Int | String

def f(v: Num): Int =
  v match
    case 0 => 1
    case n: Int if n > 0 => n
    case s: String => 2
    case _ => 3

@main
def main(): Unit =
  val ok = 0
