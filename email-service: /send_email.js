require('dotenv').config();
const { Resend } = require('resend');

// Initialize Resend with your API key
const resend = new Resend(process.env.RESEND_API_KEY || 're_TbR3B7eT_AEo3btsF3MNgVAqFybBDUhXn');

async function sendMail(toEmail, subject, htmlContent) {
  try {
    const response = await resend.emails.send({
      from: 'Nepal Trek Planner <noreply@nepaltrekplanner.me>',
      to: [toEmail],
      subject: subject,
      html: htmlContent,
    });

    // Check if Resend returned an error inside the response object
    if (response.error) {
      console.error('RESEND API ERROR:', response.error);
      return;
    }

    console.log('SUCCESS:', response.data ? response.data.id : response);
    return response;
  } catch (error) {
    console.error('CRITICAL ERROR:', error);
  }
}

// Extract arguments passed from C++ or command line terminal
const args = process.argv.slice(2);

if (args.length >= 2) {
  const recipient = args[0];
  const type = args[1]; // "verify", "reset", "code", or "booking"
  
  let subject = "Nepal Trek Planner Notification";
  let body = "<p>Welcome to Nepal Trek Planner!</p>";

  if (type === "verify") {
    subject = "Verify Your Account - Nepal Trek Planner";
    body = "<h2>Welcome!</h2><p>Thank you for signing up for Nepal Trek Planner. Your account has been successfully created.</p>";
  } else if (type === "reset") {
    subject = "Password Reset Successful";
    body = "<p>Your Nepal Trek Planner password has been successfully updated.</p>";
  } else if (type === "code" && args.length >= 3) {
    const code = args[2];
    subject = "Password Recovery Code";
    body = `<h2>Password Recovery</h2><p>Your 6-digit password reset code is: <strong>${code}</strong></p><p>This code will expire in 15 minutes.</p>`;
  } else if (type === "booking" && args.length >= 3) {
    const bookingDetails = args[2];
    subject = "Trek Booking Confirmation - Nepal Trek Planner";
    body = `<h2>Booking Confirmed!</h2><p>Thank you for booking with us. Here are your details:</p><p><strong>${bookingDetails}</strong></p>`;
  }

  sendMail(recipient, subject, body);
} else {
  console.log("No arguments provided. Running test email...");
  sendMail('kshitijsen@gmail.com', 'Test Email', '<h1>It works!</h1><p>Sent using custom domain + Resend!</p>');
}