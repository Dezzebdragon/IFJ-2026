import ifj26.*

@main def main(): Unit =
  val x = -1
  val r = x match
    case -1 => "minus one"
    case _ => "other"
  print(r)
  print("\n")
