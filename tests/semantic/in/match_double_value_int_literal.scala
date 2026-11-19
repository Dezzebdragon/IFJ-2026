import ifj26.*

def f(v: Double): String =
  v match
    case 0 => "zero"
    case -1.5 => "minus"
    case _ => "other"

@main
def main(): Unit =
  val ok = 0
